// Two and more. Families, friends and pairs go side by side where there is room and one
// behind the other where there is not; acquaintances stop for a word; strangers hold
// a door, show the way, give a hand with a pram, and fall out over a cab.
#include "Minds.h"
#include "MindsRegulars.h"
#include "SoulLegs.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr int kDone = 9;                          // the phase of somebody who has done what the boss does
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
float yawTo(const Vec3& d) { return std::atan2(d.x, d.z); }
uint32_t both2(uint32_t a, uint32_t b) { return mix(std::min(a, b), std::max(a, b)); }
} // namespace

// ---- going along with somebody ------------------------------------------------------------
bool Minds::gathered(const MindPerson& p, float within) const {
    for (uint32_t k : p.crew) {
        const MindPerson* c = find(k);
        if (c && (c->hidden || lengthXZ(c->pos - p.pos) > within)) return false;
    }
    return true;
}

// The one who leads looks back.
void Minds::company(MindPerson& p) {
    float far_ = 0.0f;
    for (size_t i = 0; i < p.crew.size();) {
        MindPerson* c = find(p.crew[i]);
        if (!c || c->boss != p.key) { p.crew.erase(p.crew.begin() + (long long)i); continue; }
        far_ = std::max(far_, c->hidden ? 6.0f : lengthXZ(c->pos - p.pos));
        ++i;
    }
    if (far_ > 5.0f) p.speed = std::min(p.speed, p.cross >= 0 ? 1.0f : 0.0f);
    else if (far_ > 2.6f) p.speed *= p.cross >= 0 ? 0.9f : 0.62f;
}

void Minds::follow(MindPerson& p, MindPerson& boss, float dt) {
    const MindTask* bt = boss.task();
    // Half way down the stairs one goes on, whatever the others are at by now.
    if (p.stair >= 0 && !p.hidden) {
        MindTask t;
        t.what = p.stairDown ? MindDo::Down : MindDo::Up; t.place = p.stair;
        const int was = p.step;
        p.phase = 1;
        doStairs(p, t, p.stairDown);
        if (p.stair < 0) { p.step = was; p.phase = kDone; }
        return;
    }
    // A new thing to do, for all of them.
    if (p.step != boss.step + 1) { release(p); p.step = boss.step + 1; p.phase = 0; p.clock = -0.7f * (float)p.rank; p.posed = false; p.gesture = MindGesture::None; if (!p.hidden) p.loose = false; }
    auto with = [&](auto&& f) {
        const int was = p.step;
        f();
        if (p.step != was && p.step != 0) { p.step = was; p.phase = kDone; }
        else if (p.step == 0) p.step = was;                   // hidden for good: the boss sees to it
    };
    // Still behind the door he has come out of.
    if (p.hidden && !boss.hidden && p.inside >= 0 && !(bt && bt->what == MindDo::Enter)) {
        if (lengthXZ(boss.pos - m_places.at(p.inside).in) < 1.6f && boss.loose) return;
        MindTask out;
        out.what = MindDo::Leave; out.place = p.inside;
        p.phase = 0; p.clock = std::max(p.clock, 0.0f);
        doLeave(p, out);
        if (!p.hidden) { p.phase = 1; p.beat = 77; }
        return;
    }
    if (p.beat == 77) {                                       // in the doorway
        MindTask out;
        out.what = MindDo::Leave; out.place = p.inside;
        with([&] { doLeave(p, out); });
        if (p.phase == kDone) { p.beat = 0; p.phase = 0; p.inside = -1; }
        return;
    }
    if (bt && p.phase != kDone) {
        MindTask t = *bt;
        switch (t.what) {
        case MindDo::Enter:
            if (boss.phase >= 2 || boss.hidden) { t.secs = 1e9f; t.buys = false; with([&] { doEnter(p, t); }); return; }
            break;
        case MindDo::Down:
            if (boss.phase >= 1) { with([&] { doStairs(p, t, true); }); return; }
            break;
        case MindDo::Up:
            if (p.clock < 0.0f) return;
            if (p.hidden || p.phase > 0) { with([&] { doStairs(p, t, false); }); return; }
            break;
        case MindDo::Sit:
            if (boss.phase >= 2 && boss.phase < 4 && p.phase == 0) t.place = boss.claim >= 0 ? boss.claim : t.place;
            if ((boss.phase >= 2 && boss.phase < 4) || p.phase > 0) { with([&] { doSit(p, t); }); return; }
            break;
        case MindDo::Bus:
            if (boss.phase == 2 || p.phase == 2) { if (p.phase == 0) { p.phase = 2; p.slot = boss.slot + p.rank; } with([&] { doBus(p, t); }); if (p.claim < 0) p.slot = 0; return; }
            break;
        case MindDo::Leave:
            if (m_places.at(t.place).kind == MindPlace::Stop && p.loose) { with([&] { doLeave(p, t); }); return; }
            break;
        default: break;
        }
    }
    if (p.hidden) return;

    // ---- beside him, or behind ----
    p.loose = false; p.steps = false; p.pos.y = 0.0f;
    const Vec3 e = boss.pos - p.pos;
    const float far_ = lengthXZ(e), going = lengthXZ(boss.vel);
    if (boss.cross >= 0) p.cross = boss.cross;
    else if (p.cross >= 0 && m_net.paved(p.pos, 0.15f)) p.cross = -1;
    const Vec3 d = going > 0.3f ? boss.vel / going : heading(boss.yaw), r(d.z, 0, -d.x);
    p.runs = boss.runs;
    if (far_ > 8.0f || (far_ > 3.5f && p.stuck > 1.5f) || (p.tick > 0.0f && far_ > 3.0f)) {
        // Lost sight of: after him by the pavements.
        p.tick -= dt;
        if (p.tick <= 0.0f || p.way.empty()) {
            const MindSpotOn to = m_net.locate(boss.pos, 9.0f, true);
            if (to.good() && begin(p, to)) p.tick = 4.0f; else p.tick = 1.0f;
            p.stuck = 0.0f;
        }
        p.straight = false; p.posed = false; p.faces = false;
        p.speed = std::max(p.pace, 1.3f) * 1.35f;
        p.doing = "catches up";
        if (far_ > 60.0f) { p.boss = 0; p.rank = 0; p.plan.clear(); p.step = 0; p.phase = 0; plan(p, -1); }
        return;
    }
    p.tick = 0.0f;
    const bool held = p.hand == boss.key, moving = going > 0.3f || boss.speed > 0.3f;
    if (moving) {
        // Is there room for two? And nobody coming the other way?
        float left = 0.9f, right = 0.9f;
        if (!boss.way.empty() && boss.leg < (int)boss.way.size() && !boss.straight) {
            const MindLeg& g = boss.way[(size_t)boss.leg];
            const MindStrip& w = m_net.strip(g.strip);
            const float up = g.s1 >= g.s0 ? 1.0f : -1.0f, at = dot(boss.pos - w.at(boss.s), w.right);
            const MindRoom m = w.roomAt(boss.s + 1.0f * up);
            right = up > 0 ? m.right - at : m.left + at; left = up > 0 ? m.left + at : m.right - at;
        }
        const float need = held ? 0.36f : 0.55f;
        p.single = std::max(0.0f, p.single - dt);
        if (p.lane != 1.0f && p.lane != -1.0f) p.lane = left > right ? -1.0f : 1.0f;
        if (p.rank == 2 && p.crew.empty()) if (const MindPerson* first = boss.crew.empty() ? nullptr : find(boss.crew[0])) if (first != &p && std::fabs(first->lane) == 1.0f) p.lane = -first->lane;
        if ((p.lane > 0 ? right : left) < need) { if ((p.lane > 0 ? left : right) > need + 0.15f && p.rank == 1) p.lane = -p.lane; else p.single = 1.8f; }
        if (p.rank >= 2 && left + right < 1.45f) p.single = 1.8f;
        if (!held && p.single < 0.5f)
            nearTo(boss.pos + d * 2.5f, [&](const MindPerson& o) {
                if (o.boss == boss.key || &o == &boss || o.hidden) return;
                const Vec3 q = o.pos - boss.pos;
                const float a = dot(q, d), b = dot(q, r) * p.lane;
                if (a > 0.3f && a < 4.5f && b > 0.15f && b < 1.15f && dot(o.vel, d) < 0.4f * going) p.single = 1.5f;
            });
        float side = p.lane * (held ? 0.50f : 0.70f), back = 0.0f;
        if (p.rank == 3) back = 1.0f;
        if (p.rank > 3) { back = 1.0f; side = -side; }
        if (p.single > 0.0f) { back = 0.85f * (float)p.rank; side = 0.12f * p.lane; }
        const Vec3 to = boss.pos + r * side - d * back;
        p.straight = true;
        p.target = to + boss.vel * 0.60f;
        p.speed = std::min(going + 1.5f * lengthXZ(to - p.pos), std::max(1.45f * std::max(going, p.pace), 1.5f));
        if (boss.runs) p.speed = std::max(p.speed, 2.3f);
        p.posed = false; p.faces = false; p.gesture = MindGesture::None;
        p.doing = "along";
        // They talk as they go: now one looks over, now the other.
        const float c = std::fmod((float)std::fmod(m_f.seconds, 3600.0) + 7.0f * unit(p.seed, 91), 9.0f);
        if (c < 2.6f) { p.looking = true; p.lookLeft = 0.2f; p.look = boss.pos + Vec3(0, 1.55f * boss.scale, 0); }
        else if (c > 4.5f && c < 6.8f && p.rank == 1) { boss.looking = true; boss.lookLeft = 0.2f; boss.look = p.pos + Vec3(0, 1.55f * p.scale, 0); }
        return;
    }
    // He stands: so do they, near, turned to what he looks at or to him.
    const bool sight = bt && bt->what == MindDo::Stay && boss.phase == 2;
    const Vec3 f = heading(boss.yaw), s(f.z, 0, -f.x);
    const float gap_ = held ? 0.50f : 0.72f;
    Vec3 to = sight || boss.kerb ? boss.pos + s * (gap_ * (p.lane < 0 ? -1.0f : 1.0f) * (p.rank > 2 ? 2.0f : 1.0f)) - f * 0.10f
                                 : boss.pos + rotate(Quat::rotY((p.rank == 1 ? 0.75f : p.rank == 2 ? -0.75f : 1.9f) * (p.lane < 0 ? -1.0f : 1.0f)), f) * (gap_ + 0.15f);
    if (!m_net.free(to, 0.25f) || !m_net.paved(to, 0.2f)) to = p.pos;
    p.doing = "waits with him";
    if (lengthXZ(to - p.pos) > (p.posed ? 0.75f : 0.35f)) { p.straight = true; p.target = to; p.speed = 1.1f; p.posed = false; p.faces = false; p.gesture = MindGesture::None; return; }
    if (sight) { stand(p, boss.yaw, bt->act == FolkAct::Photo && unit(p.seed, (uint32_t)(p.clock / 7.0f)) < 0.3f ? FolkAct::Photo : FolkAct::Gaze); p.looking = boss.looking; p.look = boss.look; p.lookLeft = 0.3f; return; }
    if (boss.kerb) { stand(p, boss.yaw, p.child ? FolkAct::Stand : idle(p, 4u)); return; }
    if (boss.aside == MindAside::Greet || boss.aside == MindAside::Ask || boss.aside == MindAside::Tell) { stand(p, yawTo(boss.pos + f * 0.4f - p.pos), FolkAct::Stand); return; }
    // Two with nothing to do talk; the others listen.
    if (p.rank == 1 && !p.child && boss.pair == 0 && boss.aside == MindAside::None && bt && bt->what == MindDo::Queue && boss.slot > 0) {
        p.pair = both2(p.key, boss.key); p.part = 1;
        stand(p, yawTo(boss.pos - p.pos), FolkAct::Talk);
    } else { p.pair = 0; stand(p, yawTo(boss.pos - p.pos), p.child ? FolkAct::Stand : idle(p, 6u)); }
}

// ---- what comes up on the way ---------------------------------------------------------------------
bool Minds::canStop(const MindPerson& p) const {
    const MindTask* t = p.task();
    if (!t || (t->what != MindDo::Go && t->what != MindDo::Round) || p.phase != 1) return false;
    if (p.kerb || p.cross >= 0 || p.late || p.runs || p.boss || p.hidden || p.loose || p.straight || p.quiet > 0.0f) return false;
    if (p.aside != MindAside::None || p.bid.what != MindBidding::None || p.role == MindRole::Jogger || p.way.empty()) return false;
    const MindStrip& w = m_net.strip(p.way[(size_t)std::min(p.leg, (int)p.way.size() - 1)].strip);
    if (w.kind == MindGround::Crossing || w.kind == MindGround::Joint || p.s < 4.0f || p.s > w.long_ - 4.0f) return false;
    const MindRoom r = w.roomAt(p.s);
    return r.left + r.right > 1.7f && gathered(p, 4.0f);
}

void Minds::startAside(MindPerson& p, MindAside a, uint32_t other, float secs) {
    p.aside = a; p.other = other; p.left = secs; p.beat = 0; p.tick = 0.0f;
    p.posed = false; p.gesture = MindGesture::None;
}

void Minds::endAside(MindPerson& p) {
    const bool far_ = p.aside == MindAside::Watch || p.aside == MindAside::Tip || p.aside == MindAside::Shelter || p.aside == MindAside::Help || p.aside == MindAside::Quarrel;
    p.aside = MindAside::None; p.other = 0; p.pair = 0; p.part = 0;
    if (p.role != MindRole::Parent && p.role != MindRole::Couple) p.hand = 0;
    p.posed = false; p.gesture = MindGesture::None; p.straight = false; p.faces = false; p.loose = false; p.steps = false;
    p.speed = 0.0f; p.beat = 0; p.stuck = 0.0f;
    p.quiet = 25.0f + 50.0f * p.roll();
    release(p);
    const MindTask* t = p.task();
    if (far_ && t && t->what == MindDo::Go) p.phase = 0;
}

// Who comes along whom here, twice a second.
void Minds::meetings(float dt) {
    m_meet_t -= dt;
    if (m_meet_t > 0.0f) return;
    m_meet_t = 0.5f;
    int busy = 0;
    for (const auto& q : m_people) busy += q->aside == MindAside::Greet || q->aside == MindAside::Ask;
    for (const auto& one : m_people) {
        MindPerson& p = *one;
        if (p.away > 95.0f || p.hidden || !canStop(p)) continue;
        const Vec3 d = heading(p.yaw);
        MindPerson* with = nullptr;
        bool friends = false;
        nearTo(p.pos, [&](const MindPerson& o) {
            if (with || &o == &p || o.key < p.key || !canStop(o)) return;
            const Vec3 e = o.pos - p.pos;
            const float l = lengthXZ(e);
            if (l < 1.6f || l > 6.5f || dot(e, d) < 0.6f * l || dot(o.vel, d) > 0.0f) return;           // face to face
            float warm = 0.0f;
            const bool two = m_legs && m_legs->knows(p.key, o.key, warm);
            const bool know = m_legs ? two && warm > 0.25f : p.number >= 0 && o.number >= 0 && m_regulars->friends(p.number, o.number);
            const float u = unit(both2(p.key, o.key), 17);
            // Those who are not on speaking terms look into a window.
            if (two && warm < 0.0f) return;
            if (know || (busy < 10 && u < 0.075f)) { with = m_by.at(o.key); friends = know; }
        });
        if (!with) continue;
        MindPerson& o = *with;
        const float u = unit(both2(p.key, o.key), 19);
        const bool lost = !friends && (p.role == MindRole::Tourist || o.role == MindRole::Tourist || u < 0.30f);
        // To the side of the houses, out of the stream.
        const MindStrip& w = m_net.strip(p.way[(size_t)p.leg].strip);
        const Vec3 mid = lerp(p.pos, o.pos, 0.5f);
        const float s = dot(mid - w.from, w.dir);
        const MindRoom m = w.roomAt(s);
        const float side = w.in > 0 ? m.right - 0.15f : w.in < 0 ? -m.left + 0.15f : clampf(dot(mid - w.from, w.right), -m.left, m.right);
        const Vec3 at = w.at(s, side), along = w.dir * (dot(p.pos - o.pos, w.dir) > 0 ? 1.0f : -1.0f);
        if (!m_net.freeLine(at - along * 0.55f, at + along * 0.55f, 0.24f)) continue;
        bool room = true;
        nearTo(at, [&](const MindPerson& k) { if (&k != &p && &k != &o && !k.hidden && k.speed < 0.1f && lengthXZ(k.pos - at) < 1.1f) room = false; });
        if (!room || keptOut(at, 0.8f)) continue;
        if (lost) {
            MindPerson& asks = o.role == MindRole::Tourist || (p.role != MindRole::Tourist && u < 0.15f) ? o : p;
            MindPerson& tells = &asks == &p ? o : p;
            startAside(asks, MindAside::Ask, tells.key, 9.0f + 6.0f * u);
            startAside(tells, MindAside::Tell, asks.key, 9.0f + 6.0f * u);
            ++counts.asks;
        } else {
            const float secs = friends ? 14.0f + 26.0f * unit(both2(p.key, o.key), 23) : 5.0f + 22.0f * unit(both2(p.key, o.key), 23);
            startAside(p, MindAside::Greet, o.key, secs);
            startAside(o, MindAside::Greet, p.key, secs);
            ++counts.greets;
            if (m_legs) m_legs->met(p.key, o.key, secs);
        }
        const float half = 0.50f;
        p.spot = at + along * half; o.spot = at - along * half;
        p.pair = o.pair = both2(p.key, o.key);
        p.part = 0; o.part = 1;
        busy += 2;
    }
}

void Minds::doAside(MindPerson& p, float dt) {
    p.tick += dt;
    MindPerson* o = p.other ? find(p.other) : nullptr;
    switch (p.aside) {
    case MindAside::Greet: case MindAside::Ask: case MindAside::Tell: {
        if (!o || o->other != p.key || o->aside == MindAside::None || o->hidden || p.tick > 45.0f + p.left) { endAside(p); return; }
        const Vec3 e = o->pos - p.pos;
        const float to = yawTo(e);
        p.looking = true; p.lookLeft = 0.3f; p.look = o->pos + Vec3(0, 1.60f * o->scale, 0);
        p.doing = p.aside == MindAside::Greet ? "greets" : p.aside == MindAside::Ask ? "asks the way" : "tells the way";
        if (p.beat == 0) {
            const bool here = walkTo(p, p.spot, 1.15f, 0.16f);
            if (here) stand(p, to, FolkAct::Stand);
            else if (p.aside == MindAside::Greet && lengthXZ(e) > 2.2f && !p.pram && !p.dog && !p.bags) p.gesture = MindGesture::Wave;       // seen from afar
            const bool his = o->beat > 0 || lengthXZ(o->pos - o->spot) < 0.42f;
            if (here && his && std::fabs(wrapPi(to - p.yaw)) < 0.5f) { p.beat = 1; p.tick = 0.0f; }
            else if (p.tick > 7.0f) { endAside(p); }
            return;
        }
        const uint32_t two = p.pair;
        if (p.aside == MindAside::Greet) {
            const float hello = 2.8f;
            const bool close = p.role == MindRole::Couple || unit(two, 3) < 0.35f || (p.number >= 0 && unit(two, 3) < 0.6f);
            const bool full = p.pram || p.dog || p.bags > 1 || o->pram || o->dog || o->bags > 1 || p.child || o->child;
            // A step up to each other for that, and half a step back to talk.
            const Vec3 mid = lerp(p.spot, o->spot, 0.5f), u = normalizeSafe(p.spot - o->spot, Vec3(1, 0, 0));
            auto step = [&](const Vec3& at) {
                if (lengthXZ(at - p.pos) < 0.06f) return false;
                p.speed = 0.6f; p.gesture = MindGesture::None;
                walkTo(p, at, 0.6f, 0.05f);
                p.faces = true; p.face = to;
                return true;
            };
            if (p.tick < hello && !full) {
                if (p.tick < 1.0f && step(mid + u * (close ? 0.23f : 0.38f))) return;
                const bool on = lengthXZ(e) < (close ? 0.60f : 0.86f);
                stand(p, to, FolkAct::Stand, !on ? MindGesture::Nod : close ? MindGesture::Hug : MindGesture::Shake);
                if (on) p.hand = o->key;
            } else if (p.tick < hello + p.left) {
                p.hand = p.role == MindRole::Couple ? p.hand : 0;
                if (close && p.tick < hello + 1.0f && step(mid + u * 0.42f)) return;
                stand(p, to, FolkAct::Talk);
            }
            else if (p.tick < hello + p.left + 1.5f) stand(p, to, FolkAct::Stand, MindGesture::Wave);
            else endAside(p);
            return;
        }
        // One does not know the way; the other does, or says so.
        const bool asks = p.aside == MindAside::Ask;
        const float a = 0.34f * p.left, b = 0.78f * p.left;
        if (p.tick < a) stand(p, to, FolkAct::Talk, asks && p.role == MindRole::Tourist ? MindGesture::Map : MindGesture::None);
        else if (p.tick < b) {
            const float way = yawTo(m_net.strip(p.way.empty() ? 0 : p.way[(size_t)std::min(p.leg, (int)p.way.size() - 1)].strip).dir) + (unit(two, 5) < 0.5f ? PI : 0.0f);
            const Vec3 there = p.pos + heading(way) * 30.0f + Vec3(0, 1.4f, 0);
            if (!asks) { stand(p, to + clampf(wrapPi(way - to), -0.7f, 0.7f), FolkAct::Stand, MindGesture::Point); p.spot = there; p.look = there; }
            else { stand(p, to, FolkAct::Stand, MindGesture::Nod); p.look = there; }
        } else if (p.tick < p.left) stand(p, to, FolkAct::Talk);
        else if (p.tick < p.left + 1.3f) stand(p, to, FolkAct::Stand, asks ? MindGesture::Wave : MindGesture::Nod);
        else endAside(p);
        return;
    }
    case MindAside::Watch: case MindAside::Tip: {
        const MindSight* s = nullptr;
        if (m_f.sights) for (const MindSight& k : *m_f.sights) if (k.id == p.other) s = &k;
        if (!s || p.tick > p.left + 25.0f) { endAside(p); return; }
        const float to = yawTo(s->pos - p.pos);
        p.looking = true; p.lookLeft = 0.3f; p.look = s->pos + Vec3(0, 1.2f, 0);
        p.doing = "watches";
        if (p.beat == 0) { if (walkTo(p, p.spot, 1.15f, 0.25f)) { p.beat = 1; p.tick = 0.0f; } else if (p.tick > 14.0f || p.stuck > 2.0f) endAside(p); return; }
        if (p.tick < p.left) {
            const uint32_t n = mix(p.seed, (uint32_t)(p.tick / 7.0f));
            if (s->kind == MindLure::Music) stand(p, to, n % 5u == 0 && !p.bags ? FolkAct::Clap : n % 5u == 1 ? FolkAct::Photo : idle(p, 2u), n % 5u > 2 ? MindGesture::Nod : MindGesture::None);
            else stand(p, to, n % 4u == 0 ? FolkAct::Photo : n % 4u == 1 ? FolkAct::ArmsFolded : idle(p, 2u));
            return;
        }
        if (p.aside == MindAside::Watch) { endAside(p); return; }
        // Up to the hat, a coin, and on.
        if (p.beat == 1) {
            const Vec3 hat = s->pos + normalizeSafe(p.pos - s->pos, Vec3(0, 0, 1)) * (s->room + 0.32f);
            if (walkTo(p, hat, 1.0f, 0.2f) || p.tick > p.left + 7.0f) { p.beat = 2; p.tick = 0.0f; p.left = 2.4f; ++counts.tips; }
            return;
        }
        stand(p, to, FolkAct::Stand, MindGesture::Tip);
        if (p.tick > 2.2f) endAside(p);
        return;
    }
    case MindAside::Hold: {
        // Beside the open door, until whoever it was has gone through.
        const int place = p.slot >= 0 && p.beat >= 0 ? p.inside : -1;
        if (place < 0 || p.tick > p.left || !o || o->hidden || (o->phase >= 3)) { p.inside = -1; endAside(p); return; }
        const MindSpot& s = m_places.at(place);
        swing(place);
        p.doing = "holds a door";
        if (walkTo(p, p.spot, 1.0f, 0.2f)) stand(p, yawTo(s.at - s.face * 0.5f - p.pos), FolkAct::Stand, MindGesture::HoldDoor);
        return;
    }
    case MindAside::Help: {
        // The other end of the pram, up the steps and then back down; or down them, backwards.
        p.doing = "helps with a pram";
        if (p.beat == 2) {
            const MindSpot& s = m_places.at(p.inside);
            const float along = dot(p.pos - s.at, s.face);
            p.loose = p.steps = along > 0.1f;
            p.pos.y = s.climb(std::max(along, 0.0f));
            if (walkTo(p, s.at, 1.0f, 0.3f) || p.tick > 8.0f) { p.pos.y = 0.0f; p.inside = -1; p.block = m_net.blockAt(p.pos); endAside(p); }
            return;
        }
        if (!o || p.tick > 30.0f) { p.pos.y = 0.0f; endAside(p); return; }
        const MindTask* t = o->task();
        const bool down = t && t->what == MindDo::Leave;
        if (o->hidden || !t || (t->what != MindDo::Enter && !down) || !o->pram) { if (p.beat == 1) { p.beat = 2; p.tick = 0.0f; ++counts.helps; } else endAside(p); return; }
        const MindSpot& s = m_places.at(t->place);
        p.inside = t->place;
        const float deep = dot(s.in - s.at, s.face) - 0.45f, along = std::min(dot(o->pos - s.at, s.face) + (down ? -1.45f : 1.45f), deep), me = dot(p.pos - s.at, s.face);
        const Vec3 front = s.at + s.face * along;
        if (lengthXZ(p.pos - s.at) < 1.6f || me > 0.1f) p.loose = p.steps = true;
        p.pos.y = s.climb(std::max(me, 0.0f));
        if (p.beat == 0) {
            if (walkTo(p, front, 1.4f, 0.35f)) { p.beat = 1; o->tick = 99.0f; }
            return;
        }
        p.loose = p.steps = true;
        p.straight = true; p.target = front; p.speed = 0.9f; p.faces = true; p.face = down ? s.yaw() : wrapPi(s.yaw() + PI);
        p.gesture = MindGesture::Lift; p.posed = lengthXZ(p.vel) < 0.1f; p.act = FolkAct::Stand;
        return;
    }
    case MindAside::Shelter:
        p.doing = "shelters";
        if (m_f.rain < 0.22f || p.tick > p.left) { p.inside = -1; endAside(p); return; }
        if (walkTo(p, p.spot, 1.9f, 0.2f)) {
            if (p.beat == 0) { p.beat = 1; ++counts.shelters; }
            p.looking = std::fmod(p.tick + 5.0f * unit(p.seed, 4), 11.0f) < 3.0f; p.lookLeft = 0.3f; p.look = p.pos + heading(p.face) * 6.0f + Vec3(0, 9.0f, 0);          // will it stop?
            stand(p, p.bearing, idle(p, 5u));
        }
        return;
    case MindAside::Quarrel: {
        // At the kerb with an arm up; and there is somebody else with the same idea.
        p.doing = "wants a cab";
        if (p.beat == 0) {
            if (walkTo(p, p.spot, 1.2f, 0.25f)) { p.beat = 1; p.tick = 0.0f; } else if (p.tick > 9.0f) endAside(p);
            return;
        }
        const float road = p.bearing;                     // which way the road is
        if (o && o->aside == MindAside::Quarrel && o->beat >= 1 && p.beat < 3) {
            const Vec3 e = o->pos - p.pos;
            const float l = lengthXZ(e);
            if (p.beat == 1) { p.beat = 2; p.tick = 0.0f; if (p.key < o->key) ++counts.quarrels; }
            if (l > 1.35f && p.key > o->key && p.tick < 8.0f) { walkTo(p, o->pos - e * (1.15f / l), 1.3f, 0.2f); return; }
            p.looking = true; p.lookLeft = 0.3f; p.look = o->pos + Vec3(0, 1.6f * o->scale, 0);
            // First one, then the other, then both.
            const bool mine = std::fmod(p.tick, 5.0f) < 2.7f ? p.part == 0 : p.part == 1;
            stand(p, yawTo(e), FolkAct::Stand, mine || p.tick > 8.0f ? MindGesture::Scold : MindGesture::None);
            if (p.tick > 12.5f) { if (p.part == 1) endAside(p); else { p.beat = 3; p.tick = 0.0f; p.left = 8.0f; } }
            return;
        }
        stand(p, road, FolkAct::Stand, std::fmod(p.tick, 7.0f) < 4.4f ? MindGesture::Hail : MindGesture::Watch);
        if (p.tick > p.left) endAside(p);
        return;
    }
    case MindAside::Sniff:
        // The dog has found something.
        p.doing = "dog";
        p.speed = 0.0f; p.straight = true; p.target = p.pos;
        if (p.tick > 1.0f) stand(p, p.yaw, p.left > 5.0f ? FolkAct::Stand : FolkAct::Stand, p.left > 6.5f ? MindGesture::Crouch : MindGesture::None);
        if (p.tick > p.left) endAside(p);
        return;
    case MindAside::Pause: {
        // Aside, and a look at the telephone or the watch.
        p.doing = "pauses";
        const bool there = walkTo(p, p.spot, 1.0f, 0.2f);
        if (there) { if (p.beat == 0) { p.beat = 1; p.tick = 0.0f; } stand(p, p.bearing, unit(p.key, 8) < 0.7f ? FolkAct::Phone : FolkAct::Stand, unit(p.key, 8) < 0.7f ? MindGesture::None : MindGesture::Watch); }
        if (p.tick > p.left) endAside(p);
        return;
    }
    default: endAside(p);
    }
}

// ---- what catches the eye ----------------------------------------------------------------------------
// A few times a second for those near: what is there to look at, and is it worth stopping?
void Minds::notice(MindPerson& p) {
    const Vec3 d = heading(p.yaw);
    const float t = (float)std::fmod(m_f.seconds, 36000.0);
    // Something is going on.
    if (m_f.sights)
        for (const MindSight& s : *m_f.sights) {
            const Vec3 e = s.pos - p.pos;
            const float l = lengthXZ(e);
            if (l > s.reach || l < 0.5f) continue;
            const float want = s.pull * (0.35f + p.nosy);
            if (!p.looking && dot(e, d) > -0.3f * l && unit(p.seed, s.id) < want + 0.25f) { p.looking = true; p.lookLeft = 1.0f + 1.5f * p.roll(); p.look = s.pos + Vec3(0, 1.2f, 0); }
            if (p.tipped == s.id || !canStop(p) || l > std::min(s.reach, 17.0f)) continue;
            p.tipped = s.id;                                  // one makes up one's mind once
            if (unit(mix(p.seed, s.id), 5) > want * 0.75f) continue;
            // A place in the round, none in front of another.
            for (int k = 0; k < 7; ++k) {
                const uint32_t n = mix(p.seed, 0x51u + (uint32_t)k);
                const float a = yawTo(p.pos - s.pos) + 1.5f * folk::both(n, 1), r = s.room + 0.7f + 0.55f * (float)(k / 2) + 0.5f * unit(n, 2);
                const Vec3 q = s.pos + heading(a) * r;
                bool full = !m_net.free(q, 0.28f) || !m_net.paved(q, 0.3f) || !m_net.freeLine(p.pos, q, 0.24f);
                nearTo(q, [&](const MindPerson& o) { full |= &o != &p && !o.hidden && lengthXZ((o.aside == p.aside ? o.pos : o.aside == MindAside::Watch || o.aside == MindAside::Tip ? o.spot : o.pos) - q) < 0.62f; });
                if (full) continue;
                startAside(p, s.kind == MindLure::Music && unit(n, 3) < 0.45f ? MindAside::Tip : MindAside::Watch, s.id, 7.0f + 26.0f * p.nosy * p.roll() + (s.kind == MindLure::Accident ? 6.0f : 0.0f));
                p.spot = q;
                return;
            }
        }
    if (p.looking) return;
    // Where they are about to turn; and both ways before a road.
    if (!p.way.empty() && !p.straight && p.leg < (int)p.way.size()) {
        if (p.kerb || p.cross >= 0) {
            const MindStrip& w = m_net.strip(p.way[(size_t)std::min(p.leg + (p.kerb && m_net.strip(p.way[(size_t)p.leg].strip).kind != MindGround::Crossing ? 1 : 0), (int)p.way.size() - 1)].strip);
            const float side = std::sin(t * 1.1f + 6.0f * unit(p.seed, 12)) > 0 ? 1.0f : -1.0f;
            if (p.roll() < 0.5f) { p.looking = true; p.lookLeft = 0.9f + p.roll(); p.look = p.pos + w.right * (side * 14.0f) + w.dir * 5.0f + Vec3(0, 1.2f, 0); }
            return;
        }
        const MindLeg& g = p.way[(size_t)p.leg];
        const float rest = std::fabs(g.s1 - p.s);
        if (p.leg + 1 < (int)p.way.size() && rest < 4.5f && rest > 0.8f) {
            const MindLeg& n = p.way[(size_t)p.leg + 1];
            const Vec3 nd = m_net.strip(n.strip).dir * (n.s1 >= n.s0 ? 1.0f : -1.0f), here = m_net.strip(g.strip).dir * (g.s1 >= g.s0 ? 1.0f : -1.0f);
            if (dot(nd, here) < 0.7f) { p.looking = true; p.lookLeft = 1.2f; p.look = p.pos + here * rest + nd * 9.0f + Vec3(0, 1.5f, 0); return; }
        }
    }
    // Up at a house, into a window, at somebody who comes the other way.
    if (p.roll() < 0.10f + 0.16f * p.nosy) {
        const Vec3 r(d.z, 0, -d.x);
        const float u = p.roll();
        const MindPerson* who = nullptr;
        if (u < 0.45f) nearTo(p.pos + d * 3.0f, [&](const MindPerson& o) { if (&o != &p && !o.hidden && dot(o.pos - p.pos, d) > 1.0f) who = &o; });
        p.looking = true; p.lookLeft = 0.8f + 1.4f * p.roll();
        if (who) p.look = who->pos + Vec3(0, 1.55f * who->scale, 0);
        else p.look = p.pos + d * 7.0f + r * ((p.roll() < 0.5f ? -1.0f : 1.0f) * (3.0f + 5.0f * p.roll())) + Vec3(0, p.role == MindRole::Tourist ? 10.0f * p.roll() + 2.0f : 1.2f + 2.0f * p.roll(), 0);
    }
    if (!canStop(p)) return;
    const MindStrip& w = m_net.strip(p.way[(size_t)p.leg].strip);
    // Wet through.
    // The old and those with children sooner, the hurried hardly; in a cloudburst nearly everybody, umbrella or not.
    const float pours = saturate((m_f.rain - 0.35f) / 0.5f);
    const float dodge = pours <= 0.0f || w.in == 0.0f ? 0.0f : p.umbrella ? 0.05f * saturate(2.0f * pours - 1.2f) : (0.05f + 0.22f * pours) * (p.old || p.child ? 1.8f : 1.0f) * (unit(p.seed, 91) < 0.25f ? 0.25f : 1.0f);
    if (dodge > 0.0f && p.roll() < dodge) {
        const int k = m_places.nearest(MindPlace::Nook, p.pos + d * 6.0f, 14.0f);
        // There is room for three under one awning, and one does not mind strangers now.
        for (int slot = 0; k >= 0 && slot < 3; ++slot) {
            if (holder(k, slot)) continue;
            const MindSpot& n = m_places.at(k);
            const Vec3 at = n.at + Vec3(n.face.z, 0, -n.face.x) * (slot == 0 ? 0.0f : slot == 1 ? 0.78f : -0.78f);
            if (!m_net.free(at, 0.26f) || !m_net.freeLine(p.pos, at, 0.22f)) continue;
            startAside(p, MindAside::Shelter, 0, 40.0f + 90.0f * p.roll());
            claim(p, k, slot);
            p.inside = k; p.spot = at; p.bearing = n.yaw() + (slot == 0 ? 0.0f : slot == 1 ? -0.3f : 0.3f);
            return;
        }
    }
    if (p.dog && p.roll() < 0.045f) { startAside(p, MindAside::Sniff, 0, 3.0f + 5.0f * p.roll()); return; }
    if (w.kind != MindGround::Pavement || !p.crew.empty() || p.pram || p.dog) return;
    const float u = p.roll();
    const MindRoom m = w.roomAt(p.s);
    if (u < 0.0035f) {
        const float side = w.in > 0 ? m.right : -m.left;
        const Vec3 q = w.at(p.s + dot(d, w.dir) * 1.8f, side * 0.95f);
        bool full = !m_net.free(q, 0.26f) || keptOut(q, 0.4f);
        nearTo(q, [&](const MindPerson& o) { full |= &o != &p && !o.hidden && lengthXZ(o.pos - q) < 0.9f; });
        if (full) return;
        startAside(p, MindAside::Pause, 0, 4.0f + 8.0f * p.roll());
        p.spot = q; p.bearing = yawTo(w.right * -w.in) + 0.5f * folk::both(p.seed, 14);
        return;
    }
    // A cab would be the thing. Avenues only.
    if (w.avenue && w.in != 0.0f && u > 0.9988f && p.role != MindRole::Pupil && !p.child) {
        const float side = w.in > 0 ? -m.left : m.right;
        auto kerb = [&](float s) { return w.at(s, side); };
        const Vec3 q = kerb(p.s);
        if (!m_net.free(q, 0.26f) || keptOut(q, 0.5f)) return;
        startAside(p, MindAside::Quarrel, 0, 14.0f + 16.0f * p.roll());
        p.spot = q; p.bearing = yawTo(w.right * -w.in); p.part = 0;
        // Another who has been about to do the same, and thinks he was first.
        MindPerson* rival = nullptr;
        nearTo(p.pos, [&](const MindPerson& o) { if (!rival && &o != &p && canStop(o) && o.crew.empty() && !o.pram && !o.dog && !o.child && o.key % 2u == p.key % 2u && o.way[(size_t)o.leg].strip == p.way[(size_t)p.leg].strip) rival = m_by.at(o.key); });
        if (rival) {
            const Vec3 q2 = kerb(p.s + dot(d, w.dir) * 2.4f);
            if (m_net.free(q2, 0.26f)) {
                startAside(*rival, MindAside::Quarrel, p.key, 20.0f);
                rival->spot = q2; rival->bearing = p.bearing; rival->part = 1;
                p.other = rival->key;
            }
        }
    }
}

} // namespace pm
