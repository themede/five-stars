// Doing what the plan says: through doors, down stairs, into a line, on to a bench, aboard.
#include "Minds.h"
#include "../world/NySubway.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr int kDoorway = 200;                     // the slot of whoever is in the doorway itself
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
float yawTo(const Vec3& d) { return std::atan2(d.x, d.z); }
uint32_t both(uint32_t a, uint32_t b) { return mix(std::min(a, b), std::max(a, b)); }
} // namespace

const char* mindGestureName(MindGesture g) {
    static const char* const k[(int)MindGesture::Count] = { "none", "wave", "shake", "hug", "smoke", "point", "tip", "hail", "scold", "holddoor", "watch", "crouch", "beckon", "nod", "map",
        "duck", "handsup", "bend", "lift", "run", "holdhand", "pram", "lead", "umbrella" };
    return k[(int)g];
}

// ---- small things ------------------------------------------------------------------------
bool Minds::claim(MindPerson& p, int place, int slot) {
    const uint64_t k = (uint64_t)(uint32_t)place << 8 | (uint32_t)slot;
    const auto i = m_held.find(k);
    if (i != m_held.end() && i->second != p.key) { if (find(i->second)) return false; }
    release(p);
    m_held[k] = p.key;
    p.claim = place; p.slot = slot;
    return true;
}
void Minds::release(MindPerson& p) {
    if (p.claim < 0) return;
    const auto i = m_held.find((uint64_t)(uint32_t)p.claim << 8 | (uint32_t)p.slot);
    if (i != m_held.end() && i->second == p.key) m_held.erase(i);
    p.claim = -1; p.slot = 0;
}

void Minds::next(MindPerson& p) {
    release(p);
    ++p.step;
    p.phase = 0; p.clock = 0.0f;
    p.posed = false; p.faces = false; p.straight = false; p.loose = false; p.steps = false;
    p.gesture = MindGesture::None; p.pair = 0; p.kerb = false;
    p.speed = 0.0f;
}

bool Minds::begin(MindPerson& p, const MindSpotOn& to) {
    MindSpotOn from;
    if (p.cross >= 0) {
        const MindStrip& w = m_net.strip(p.cross);
        from.strip = p.cross; from.s = clampf(dot(p.pos - w.from, w.dir), 0.0f, w.long_);
    } else from = m_net.locate(p.pos, 9.0f);
    p.leg = 0;
    p.goal = to;
    p.straight = false; p.faces = false; p.posed = false;
    if (!m_net.route(from, to, p.seed + (uint32_t)p.step * 31u + (uint32_t)p.beat, p.way)) { p.way.clear(); return false; }
    return true;
}

bool Minds::walkTo(MindPerson& p, const Vec3& at, float speed, float within) {
    const float d = lengthXZ(at - p.pos);
    p.straight = true; p.target = at;
    // Once there one does not shuffle about for a hand's breadth.
    const float enough = p.speed > 0.0f ? within : within + 0.22f;
    if (d < enough) { p.speed = 0.0f; return true; }
    p.speed = speed; p.faces = false; p.posed = false;
    return false;
}

bool Minds::onWay(MindPerson& p) {
    p.straight = false; p.faces = false;
    if (p.way.empty()) return true;
    if (p.leg + 1 < (int)p.way.size()) return false;
    const MindLeg& g = p.way.back();
    return std::fabs(g.s1 - p.s) < 0.9f;
}

void Minds::stand(MindPerson& p, float yaw, FolkAct a, MindGesture g) {
    p.speed = 0.0f; p.faces = true; p.face = yaw;
    const bool there = std::fabs(wrapPi(yaw - p.yaw)) < 0.45f && lengthXZ(p.vel) < 0.25f;
    if (!there) { if (p.act != a || p.gesture != g) p.posed = false; return; }
    if (!p.posed || p.act != a || p.gesture != g) p.since = 0.0f;
    p.posed = true; p.act = a; p.gesture = g;
}

FolkAct Minds::idle(const MindPerson& p, uint32_t n) const {
    if (p.child) return FolkAct::Stand;
    if (p.umbrella && m_f.rain > 0.15f) return FolkAct::Stand;
    if (p.carry == FolkCarry::Cup) return FolkAct::Cup;
    if (p.bags) return FolkAct::Bags;
    static const FolkAct k[] = { FolkAct::Stand, FolkAct::Phone, FolkAct::Pockets, FolkAct::ArmsFolded, FolkAct::Wait, FolkAct::Phone, FolkAct::Stand, FolkAct::OnHips };
    return k[mix(p.seed, 800u + n) % 8u];
}

void Minds::hide(MindPerson& p) { p.hidden = true; p.speed = 0.0f; p.vel = p.want = Vec3(); p.posed = false; p.stuck = 0.0f; }

void Minds::swing(int place) {
    const MindSpot& s = m_places.at(place);
    const Vec3 at = s.room ? s.at + s.face * 0.35f : s.in - s.face * 0.75f;
    for (MindDoor& d : m_doors) if (d.place == place) { d.open = 1.0f; return; }
    const float land = s.room ? Land::floorAt(s.in.x, s.in.z) : Land::streetAt(s.at.x, s.at.z);      // relief: as ground()
    m_doors.push_back({ at + Vec3(0, s.high + land, 0), s.yaw(), 1.0f, place });
}

// Steps, and a pram. Is there nobody? True: somebody is on the way, wait for them.
bool Minds::askHelp(MindPerson& p) {
    if (p.tick >= 50.0f) return false;
    if (p.tick == 0.0f) {
        p.tick = 60.0f;
        for (const auto& q : m_people) {
            const MindPerson& o = *q;
            if (lengthXZ(o.pos - p.pos) > 11.0f || &o == &p || o.child || o.old || o.pram || o.dog || o.bags || !o.crew.empty() || !canStop(o) || unit(o.seed, 15) > 0.75f) continue;
            startAside(*q, MindAside::Help, p.key, 30.0f);
            p.tick = 1.0f; p.other = o.key; p.clock = 0.0f;
            break;
        }
    }
    const MindPerson* o = p.other ? find(p.other) : nullptr;
    if (p.tick < 50.0f && o && o->aside == MindAside::Help && p.clock < 9.0f) return true;
    p.other = 0; p.tick = 60.0f;
    return false;
}

// ---- doors ---------------------------------------------------------------------------------
void Minds::doEnter(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    const float along = dot(p.pos - s.at, s.face), deep = dot(s.in - s.at, s.face);
    switch (p.phase) {
    case 0:                                                   // up to it
        p.doing = "to a door";
        p.tick = 0.0f;
        if (along > 0.35f && along < deep + 0.6f && std::fabs(dot(p.pos - s.at, Vec3(s.face.z, 0, -s.face.x))) < 0.9f) { p.phase = 2; p.clock = 0.0f; p.loose = true; return; }      // on the steps already
        if (walkTo(p, s.at, std::min(p.pace, 1.25f), 0.30f) || (p.clock > 7.0f && lengthXZ(s.at - p.pos) < 1.3f)) { p.phase = 1; p.clock = 0.0f; }
        else if (p.clock > 16.0f) { ++counts.lost; next(p); }
        return;
    case 1: {                                                 // those inside come out first
        if (p.pram && s.high > 0.3f && askHelp(p)) { p.speed = 0.0f; p.faces = true; p.face = s.yaw(); return; }
        const int who = holder(t.place, kDoorway);
        const MindPerson* o = who ? find((uint32_t)who) : nullptr;
        const bool mine = o && (o->boss == p.key || (p.boss && (o->boss == p.boss || o->key == p.boss)));
        if (o && o != &p && !mine && p.clock < 7.0f) {
            const Vec3 r(s.face.z, 0, -s.face.x);
            const Vec3 side = s.at + r * ((unit(p.seed, 9) < 0.5f ? 1.0f : -1.0f) * (0.75f + 0.9f * unit(p.seed, 10))) - s.face * (0.15f + 1.0f * unit(p.seed, 11));
            if (m_net.free(side, 0.25f)) walkTo(p, side, 0.8f, 0.25f); else p.speed = 0.0f;
            return;
        }
        m_held[(uint64_t)(uint32_t)t.place << 8 | (uint32_t)kDoorway] = p.key;
        p.phase = 2; p.clock = 0.0f; p.loose = true;
        return;
    }
    case 2: {
        swing(t.place);
        p.loose = true; p.steps = s.high > 0.05f;
        const bool in = walkTo(p, s.in, p.pram ? 0.6f : 0.95f, 0.22f) || along > deep - 0.12f;
        p.pos.y = s.climb(std::max(along, 0.0f));
        // The next one need not wait until they have hung up their coat.
        if (along > 0.45f) { const auto h = m_held.find((uint64_t)(uint32_t)t.place << 8 | (uint32_t)kDoorway); if (h != m_held.end() && h->second == p.key) m_held.erase(h); }
        if (!in && p.clock < 9.0f) return;
        const auto h = m_held.find((uint64_t)(uint32_t)t.place << 8 | (uint32_t)kDoorway);
        if (h != m_held.end() && h->second == p.key) m_held.erase(h);
        ++counts.doorsIn;
        p.inside = t.place;
        p.phase = 3; p.clock = 0.0f;
        if (!(s.room && p.away < 16.0f && looked(p.pos))) hide(p);
        return;
    }
    default:
        p.doing = "inside";
        // Seen through the glass they look at what there is; behind a wall they are nowhere.
        if (!p.hidden) {
            p.loose = true;
            stand(p, s.yaw() + 0.8f * folk::both(p.seed, 5u + (uint32_t)(p.clock / 9.0f)), p.clock < 4.0f ? FolkAct::Stand : FolkAct::Gaze);
            if (!looked(p.pos) || p.away > 20.0f) hide(p);
        }
        if (t.last) { if (p.hidden) { ++counts.arrivals; p.step = (int)p.plan.size(); } return; }
        if (p.clock < t.secs) return;
        if (t.buys) {
            ++counts.bought;
            if (s.kind == MindPlace::Eatery) p.carry = FolkCarry::Cup; else { ++p.bags; if (p.carry == FolkCarry::Free) p.carry = FolkCarry::Bag; }
        }
        if (p.role == MindRole::Courier && p.carry == FolkCarry::Paper && unit(p.seed, (uint32_t)p.step) < 0.3f) p.carry = FolkCarry::Free;
        const bool hid = p.hidden;
        next(p);
        p.hidden = hid;
        p.pos = s.in; p.loose = true;
        return;
    }
}

void Minds::doLeave(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    if (s.kind == MindPlace::Stop) {                          // off a bus: over to the kerb, and out of the way
        p.loose = true; p.doing = "off the bus";
        if (walkTo(p, s.at, 1.1f, 0.5f) || p.clock > 8.0f || m_net.paved(p.pos, 0.5f)) { p.block = m_net.blockAt(p.pos); next(p); }
        return;
    }
    p.loose = true;
    if (p.phase == 0) {
        const int who = holder(t.place, kDoorway);
        const MindPerson* o = who ? find((uint32_t)who) : nullptr;
        if (p.clock < 0.0f || (o && o != &p && p.clock < 10.0f)) return;
        // Not into the player's face.
        if (p.hidden && m_f.afoot && lengthXZ(m_f.player - s.in) < 1.1f && p.clock < 20.0f) return;
        m_held[(uint64_t)(uint32_t)t.place << 8 | (uint32_t)kDoorway] = p.key;
        if (p.hidden) { p.pos = s.in; p.pos.y = s.high; p.yaw = wrapPi(s.yaw() + PI); p.vel = Vec3(); }
        p.hidden = false; p.phase = 1; p.clock = 0.0f; p.tick = 0.0f;
        ++counts.doorsOut;
        m_doorAt[t.place] = m_f.seconds;
    }
    swing(t.place);
    p.doing = "out of a door";
    p.steps = s.high > 0.05f;
    const float along = dot(p.pos - s.at, s.face);
    p.pos.y = s.climb(std::max(along, 0.0f));
    if (p.pram && s.high > 0.3f && along < s.rise1 + 0.25f && along > s.rise0 + 0.3f && askHelp(p)) { p.speed = 0.0f; p.faces = true; p.face = wrapPi(s.yaw() + PI); return; }
    if (!walkTo(p, s.at, p.pram ? 0.6f : 1.05f, 0.30f) && along > 0.12f && p.clock < 9.0f) return;
    const auto h = m_held.find((uint64_t)(uint32_t)t.place << 8 | (uint32_t)kDoorway);
    if (h != m_held.end() && h->second == p.key) m_held.erase(h);
    p.pos.y = 0.0f;
    p.block = m_net.blockAt(p.pos);
    next(p);
    // Somebody wants in: the door is kept open for them.
    if (p.boss || !p.crew.empty() || p.pram || p.nerve > 0.9f) return;
    const MindPerson* who = nullptr;
    nearTo(s.at, [&](const MindPerson& o) { const MindTask* w = o.task(); if (&o != &p && !o.hidden && w && w->what == MindDo::Enter && w->place == t.place && o.phase <= 1 && lengthXZ(o.pos - s.at) < 5.5f) who = &o; });
    const Vec3 r(s.face.z, 0, -s.face.x);
    if (!who || s.high > 0.3f) return;
    for (float e : { 0.72f, -0.72f }) {
        const Vec3 q = s.at + r * e + s.face * 0.08f;
        if (!m_net.free(q, 0.24f)) continue;
        startAside(p, MindAside::Hold, who->key, 7.5f);
        p.inside = t.place; p.spot = q;
        ++counts.holds;
        return;
    }
}

// ---- the subway -------------------------------------------------------------------------------
void Minds::doStairs(MindPerson& p, const MindTask& t, bool down) {
    const MindSpot& s = m_places.at(t.place);
    const float along = dot(p.pos - s.at, s.face);
    const Vec3 r(s.face.z, 0, -s.face.x);
    // Down on the right, up on the right: two lines that do not meet.
    const Vec3 lane = r * (0.42f * (down ? 1.0f : -1.0f)), foot = s.in + s.face * (0.28f * nysub::kFlight + 1.2f);
    p.doing = "stairs";
    if (down) {
        if (p.phase == 0) {
            if (walkTo(p, s.at + lane * 0.8f - s.face * 0.3f, std::min(p.pace, 1.3f), 0.40f) || (p.clock > 6.0f && lengthXZ(s.at - p.pos) < 1.4f)) { p.phase = 1; p.clock = 0.0f; }
            else if (p.clock > 18.0f) { ++counts.lost; next(p); }
            return;
        }
        p.loose = p.steps = true; p.stair = t.place; p.stairDown = true;
        const bool there = walkTo(p, Vec3(foot.x, 0, foot.z) + lane, p.pram ? 0.45f : 0.80f, 0.35f);
        p.pos.y = std::min(s.climb(std::max(along, 0.0f)), 0.0f);
        const float deep = dot(s.in - s.at, s.face);
        if (there || (along > deep && !looked(p.pos)) || p.clock > 24.0f) { ++counts.stairsIn; ++counts.arrivals; p.stair = -1; hide(p); p.step = (int)p.plan.size(); }
        return;
    }
    if (p.phase == 0) {
        if (p.clock < 0.0f) return;
        // One after another.
        const Vec3 from = Vec3(s.in.x, 0, s.in.z) + lane;
        bool full = false;
        nearTo(from, [&](const MindPerson& o) { full |= &o != &p && !o.hidden && o.steps && lengthXZ(o.pos - from) < 0.85f; });
        if (full) { p.clock = -0.4f; return; }
        p.pos = from;
        p.pos.y = s.climb(dot(s.in - s.at, s.face));
        p.yaw = wrapPi(s.yaw() + PI);
        p.hidden = false; p.phase = 1; p.clock = 0.0f; p.loose = p.steps = true; p.stair = t.place; p.stairDown = false;
        ++counts.stairsOut;
        return;
    }
    p.loose = p.steps = true;
    const Vec3 top = s.at - s.face * 0.55f + lane;
    const bool out = walkTo(p, top, 0.80f, 0.35f);
    p.pos.y = std::min(s.climb(std::max(along, 0.0f)), 0.0f);
    if (out || along < -0.2f || (p.clock > 22.0f && along < s.rise0)) { p.pos.y = 0.0f; p.stair = -1; p.block = m_net.blockAt(p.pos); next(p); }
}

// ---- a line at a stall ----------------------------------------------------------------------------
void Minds::doQueue(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    const int most = (int)s.line.size();
    auto taken = [&](int i) { const int k = holder(t.place, i); return k && (uint32_t)k != p.key && find((uint32_t)k); };
    auto at = [&](int i) { return i == 0 ? s.at : s.line[(size_t)i - 1]; };
    p.doing = "queue";
    if (p.phase == 0) {
        int last = -1;
        for (int i = 0; i <= most; ++i) if (taken(i)) last = i;
        if (last >= most || last > 4 || !claim(p, t.place, last + 1)) { next(p); return; }              // too long a line for a coffee
        p.phase = 1; p.clock = 0.0f;
        return;
    }
    if (p.slot > 0 && !taken(p.slot - 1) && p.speed == 0.0f && p.still > 0.35f) claim(p, t.place, p.slot - 1);
    const Vec3 q = at(p.slot);
    if (!walkTo(p, q, 0.9f, 0.20f)) { if (p.clock > 80.0f) next(p); return; }
    if (p.slot > 0) {
        const Vec3 ahead = at(p.slot - 1) - q;
        const FolkAct a = p.clock > 5.0f ? idle(p, (uint32_t)p.step) : FolkAct::Stand;
        stand(p, yawTo(ahead) + 0.10f * folk::both(p.seed, 77), a);
        if (p.clock > 80.0f) next(p);
        return;
    }
    if (p.phase == 1) { p.phase = 2; p.clock = 0.0f; }
    // Says what it is to be, pays, takes it.
    stand(p, s.yaw(), FolkAct::Stand, p.clock > 3.0f ? MindGesture::Tip : MindGesture::None);
    if (p.clock < 6.0f + 4.0f * unit(p.seed, 78)) return;
    ++counts.bought;
    p.carry = s.shop == 1 ? FolkCarry::Paper : FolkCarry::Cup;
    next(p);
}

// ---- a bench ------------------------------------------------------------------------------------------
void Minds::doSit(MindPerson& p, const MindTask& t) {
    if (p.phase == 0) {
        // The seat they thought of, or one beside it.
        int seat = -1;
        for (int o : { 0, 1, -1, 2, -2, 3, -3, 4, -4 }) {
            const int k = t.place + o;
            if (k < 0 || k >= (int)m_places.all().size() || m_places.at(k).kind != MindPlace::Bench || lengthXZ(m_places.at(k).at - m_places.at(t.place).at) > 6.0f) continue;
            if (claim(p, k, 0)) { seat = k; break; }
        }
        if (seat < 0 || m_f.rain > 0.3f) { next(p); return; }
        p.phase = 1; p.clock = 0.0f;
        return;
    }
    const MindSpot& s = m_places.at(p.claim >= 0 ? p.claim : t.place);
    p.doing = "bench";
    switch (p.phase) {
    case 1:
        if (walkTo(p, s.at, 1.0f, 0.16f)) { p.phase = 2; p.clock = 0.0f; }
        else if (p.clock > 14.0f) next(p);
        return;
    case 2:                                                   // turns round before it
        p.speed = 0.0f; p.faces = true; p.face = s.yaw();
        if (std::fabs(wrapPi(p.yaw - p.face)) < 0.12f || p.clock > 3.0f) { p.phase = 3; p.clock = 0.0f; p.spot = p.pos; ++counts.sat; }
        return;
    case 3: case 4: {
        const float u = smoothstep01(p.clock / 0.75f);
        p.loose = true; p.speed = 0.0f; p.vel = p.want = Vec3(); p.faces = true; p.face = s.yaw();
        if (p.phase == 3) {
            const Vec3 q = lerp(p.spot, s.in, u);
            p.pos = Vec3(q.x, 0, q.z);
            if (!p.posed) p.since = 0.0f;
            p.posed = true;
            // Somebody to talk to next to them.
            FolkAct a = t.act;
            p.pair = 0;
            for (int o : { -1, 1 }) {
                const int k = p.claim + o;
                if (k < 0 || k >= (int)m_places.all().size() || m_places.at(k).kind != MindPlace::Bench || lengthXZ(m_places.at(k).at - s.at) > 1.0f) continue;
                const MindPerson* m = find((uint32_t)holder(k, 0));
                if (!m || (m->boss ? m->boss : m->key) != (p.boss ? p.boss : p.key) || m->phase < 3) continue;
                a = FolkAct::SitTalk; p.pair = mix(std::min(p.key, m->key), 36); p.part = m->key < p.key ? 1 : 0;
            }
            p.act = a;
            const MindPerson* boss = p.boss ? find(p.boss) : nullptr;
            const bool up = boss ? !(boss->task() && boss->task()->what == MindDo::Sit && boss->phase <= 3 && boss->phase > 0) : p.clock > t.secs;
            if ((up && p.clock > 2.0f) || m_f.rain > 0.35f) { p.phase = 4; p.clock = 0.0f; p.posed = false; p.pair = 0; }
        } else {
            const Vec3 q = lerp(s.in, s.at, u);
            p.pos = Vec3(q.x, 0, q.z);
            if (p.clock > 0.75f) { p.block = m_net.blockAt(p.pos); next(p); }
        }
        return;
    }
    default: next(p);
    }
}

// ---- a window, a view, a wall ----------------------------------------------------------------------------
void Minds::doStay(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    if (p.phase == 0) {
        if (!claim(p, t.place, 0)) { next(p); return; }
        p.phase = 1; p.clock = 0.0f;
        return;
    }
    if (p.phase == 1) {
        if (walkTo(p, s.at, 1.0f, 0.20f)) { p.phase = 2; p.clock = 0.0f; if (s.kind == MindPlace::Window) ++counts.windows; if (t.gesture == MindGesture::Smoke) ++counts.smokes; }
        else if (p.clock > 14.0f) next(p);
        return;
    }
    p.doing = s.kind == MindPlace::Window ? "window" : s.kind == MindPlace::Sight ? "sight" : "nook";
    FolkAct a = t.act;
    if (s.kind == MindPlace::Sight) {
        // Looks first; then the camera; then looks again, or what was the picture for.
        const float c = std::fmod(p.clock + 2.0f * unit(p.seed, 3), 17.0f);
        a = t.act == FolkAct::Photo && c > 4.0f && c < 10.0f ? FolkAct::Photo : FolkAct::Gaze;
        if (a == FolkAct::Photo && p.act != a && p.posed) ++counts.photos;
        p.looking = true; p.lookLeft = 0.5f; p.look = p.pos + s.face * 30.0f + Vec3(0, 14.0f, 0);
    }
    p.fit.wall = 0.27f;
    stand(p, s.yaw(), a, t.gesture);
    if (p.clock > t.secs || (m_f.rain > 0.35f && !p.umbrella && s.kind == MindPlace::Sight && p.clock > 3.0f)) next(p);
}

// ---- the bus ------------------------------------------------------------------------------------------------
void Minds::doBus(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    if (p.phase == 0) {
        for (int i = 0; i < std::min((int)s.line.size(), 12); ++i) if (claim(p, t.place, i)) break;
        p.phase = 1; p.clock = 0.0f;
        p.spot = p.claim == t.place && !s.line.empty() ? s.line[(size_t)p.slot] : s.at;
        return;
    }
    const MindBus* bus = nullptr;
    const MindBus* coming = nullptr;
    if (m_f.buses)
        for (const MindBus& b : *m_f.buses) {
            const float d = lengthXZ(b.pos - s.in);
            if (b.doors && d < 15.0f && lengthXZ(b.door - s.at) < 16.0f) bus = &b;
            else if (d < 70.0f && dot(s.in - b.pos, b.fwd) > 0.0f) coming = &b;
        }
    if (p.phase == 2) {
        p.doing = "boards";
        p.loose = true;
        if (!bus) { p.phase = 1; p.loose = m_net.paved(p.pos, 0.1f) ? false : true; p.clock = 20.0f; return; }
        // One after the other.
        if (p.clock < 0.5f + 0.75f * (float)p.slot) { p.speed = 0.0f; return; }
        if (walkTo(p, bus->door, 1.15f, 0.35f) || lengthXZ(p.pos - bus->door) < 0.4f) { ++counts.rides; ++counts.arrivals; hide(p); p.step = (int)p.plan.size(); }
        return;
    }
    p.doing = "waits for the bus";
    if (bus && p.clock > 0.5f) { p.phase = 2; p.clock = 0.0f; return; }
    if (!walkTo(p, p.spot, 1.0f, 0.25f)) { if (m_net.paved(p.pos, 0.15f)) p.loose = false; return; }
    p.loose = false;
    if (coming) { p.looking = true; p.lookLeft = 0.6f; p.look = coming->pos + Vec3(0, 1.8f, 0); }
    // Up the road, where it should be by now; and at the wrist.
    const bool impatient = !coming && std::fmod(p.clock + 9.0f * unit(p.seed, 5), 19.0f) < 2.6f;
    if (impatient && unit(p.seed, 6) < 0.6f) stand(p, s.yaw() + 0.2f * folk::both(p.seed, 7), FolkAct::Stand, MindGesture::Watch);
    else stand(p, s.yaw() + 0.35f * folk::both(p.seed, 7), idle(p, 3u + (uint32_t)(p.clock / 40.0f)));
    if (p.clock > t.secs && !coming) {                        // on foot, then
        const int k = home(p, p.pos, mix(p.seed, 77u + (uint32_t)p.step));
        const int step = p.step;
        p.plan.resize((size_t)step + 1);
        if (k >= 0 && k != t.place) { goTo(p, k); if (p.plan.back().what == MindDo::Leave) p.plan.pop_back(); p.plan.back().last = true; }
        next(p);
    }
}

// Those who get off, when a bus has just opened its doors.
void Minds::alight(const MindBus& b, int place) {
    const auto was = m_busAt.find(b.id);
    if (was != m_busAt.end() && m_f.seconds - was->second < 14.0) { was->second = m_f.seconds; return; }
    m_busAt[b.id] = m_f.seconds;
    const float full = share(m_f.hour, 0.0f);
    const int n = (int)(1.0f + 3.4f * full * unit(mix(m_seed, (uint32_t)m_next), 71));
    for (int i = 0; i < n; ++i) {
        const uint32_t seed = mix(m_seed ^ 0xB05u, m_next);
        MindPerson* p = born(roleNow(seed), seed);
        if (p->pram || p->dog || p->role == MindRole::Jogger) { p->role = MindRole::Resident; p->pram = p->dog = false; }
        p->pos = b.door + b.fwd * (0.35f * (float)i); p->pos.y = 0.0f;
        p->yaw = m_places.at(place).yaw() + PI;
        MindTask off;
        off.what = MindDo::Leave; off.place = place;
        p->plan.push_back(off);
        p->clock = -0.8f * (float)i;
        plan(*p, place);
        ++counts.alights;
    }
}

// ---- when told to ------------------------------------------------------------------------------------------------
// Chatter's word goes before any plan. They keep their legs: nobody flees through a wall.
void Minds::doBid(MindPerson& p, float dt) {
    MindBid& b = p.bid;
    Vec3 e = b.target - p.pos;
    e.y = 0;
    const float d = lengthXZ(e), to = d > 0.05f ? yawTo(e) : p.yaw;
    p.doing = "bidden";
    switch (b.what) {
    case MindBidding::Stop: stand(p, to, FolkAct::Stand); break;
    case MindBidding::StepAside:
        if (p.beat == 0) { p.spot = p.pos - normalizeSafe(e, heading(p.yaw)) * 0.9f; if (!m_net.free(p.spot, 0.25f) || !m_net.paved(p.spot, 0.2f)) p.spot = p.pos; p.beat = 1; }
        if (walkTo(p, p.spot, 1.1f, 0.2f)) stand(p, to, FolkAct::Stand);
        break;
    case MindBidding::Duck: stand(p, p.yaw, FolkAct::Stand, MindGesture::Duck); break;
    case MindBidding::HandsUp: stand(p, to, FolkAct::Stand, MindGesture::HandsUp); break;
    case MindBidding::Call: stand(p, p.yaw, FolkAct::Call); break;
    case MindBidding::Film: stand(p, to, FolkAct::Photo); break;
    case MindBidding::Listen: stand(p, to, FolkAct::Stand, MindGesture::Nod); break;
    case MindBidding::Gather: case MindBidding::HelpUp: {
        // A place of their own in a crowd is asked for by a small room, and then it is that place.
        const float room = b.room > 0.05f ? b.room : 0.7f;
        if (d > room + std::min(0.4f, room) && p.beat < 2) {
            // Straight there only over the pavement; whoever is on the other side goes round by the crossing.
            bool road = false;
            for (float u = 1.0f; u < d && !road; u += 1.0f) road = !m_net.paved(p.pos + e * (u / d));
            if (d > 14.0f || road || !m_net.freeLine(p.pos, p.pos + e * ((d - room) / d), 0.25f)) {
                if (p.beat == 0) { p.beat = 1; if (!begin(p, m_net.locate(b.target, 12.0f))) p.beat = 2; }
                p.speed = std::max(b.pace, 1.2f);
                if (onWay(p)) p.beat = 2;
            } else walkTo(p, b.target - e * (room / d), std::max(b.pace, 1.2f), 0.3f);
        } else if (b.what == MindBidding::HelpUp) stand(p, to, FolkAct::Stand, MindGesture::Bend);
        else stand(p, to, FolkAct::Gaze);
        break;
    }
    case MindBidding::Flee: {
        p.speed = std::max(b.pace, 2.6f);
        if (p.beat == 0 || p.way.empty() || onWay(p) || p.stuck > 2.0f) {
            // To whichever end leads away from it, and on from there.
            const MindSpotOn on = m_net.locate(p.pos, 9.0f);
            if (!on.good()) { p.speed = 0.0f; break; }
            const MindStrip& w = m_net.strip(on.strip);
            // Not past it, however far that way may lead.
            const float side = dot(p.pos - b.target, w.dir);
            const bool up = std::fabs(side) > 0.6f && p.stuck < 2.0f ? side > 0.0f : lengthXZ(m_net.corners()[(size_t)w.b].at - b.target) > lengthXZ(m_net.corners()[(size_t)w.a].at - b.target);
            int c = up ? w.b : w.a;
            p.way.assign(1, { on.strip, on.s, up ? w.long_ : 0.0f });
            for (int k = 0; k < 3; ++k) {
                int best = -1; float far_ = 0.0f;
                for (int i : m_net.corners()[(size_t)c].strips) {
                    const MindStrip& o = m_net.strip(i);
                    const float q = lengthXZ(m_net.corners()[(size_t)(o.a == c ? o.b : o.a)].at - b.target);
                    if (i != p.way.back().strip && q > far_ && o.kind != MindGround::Crossing) { far_ = q; best = i; }
                }
                if (best < 0) break;
                const MindStrip& o = m_net.strip(best);
                p.way.push_back({ best, o.a == c ? 0.0f : o.long_, o.a == c ? o.long_ : 0.0f });
                c = o.a == c ? o.b : o.a;
            }
            p.goal = MindSpotOn(); p.leg = 0; p.beat = 1; p.stuck = 0.0f;
        }
        p.posed = false; p.gesture = MindGesture::None; p.straight = false; p.faces = false;
        break;
    }
    default: break;
    }
    b.seconds -= dt;
}

// ---- somebody is coming ------------------------------------------------------------------------------------
void Minds::doMeet(MindPerson& p, const MindTask& t) {
    const MindSpot& s = m_places.at(t.place);
    MindPerson* o = p.tryst ? find(p.tryst) : nullptr;
    if (!o || o->tryst != p.key || p.clock > t.secs) { p.tryst = 0; next(p); return; }                 // stood up, or they have met
    if (p.phase == 0) {
        if (!claim(p, t.place, 0) && !claim(p, t.place, 1)) { p.tryst = 0; next(p); return; }
        const Vec3 r(s.face.z, 0, -s.face.x);
        p.spot = s.at;
        if (p.slot == 1)
            for (float e : { 0.95f, -0.95f }) if (m_net.free(s.at + r * e, 0.25f) && m_net.paved(s.at + r * e, 0.2f)) { p.spot = s.at + r * e; break; }
        p.phase = 1;
        return;
    }
    const MindTask* w = o->task();
    const bool his = w && w->what == MindDo::Meet && o->phase == 1 && o->aside == MindAside::None && !o->hidden;
    const float d = lengthXZ(o->pos - p.pos);
    const bool sees = !o->hidden && d < 16.0f;
    if (sees) { p.looking = true; p.lookLeft = 0.4f; p.look = o->pos + Vec3(0, 1.6f * o->scale, 0); }
    p.doing = "waits for somebody";
    if (his && d < 2.4f) {
        // There you are.
        const Vec3 mid = lerp(p.pos, o->pos, 0.5f), u = normalizeSafe(p.pos - o->pos, Vec3(1, 0, 0));
        const float secs = 4.0f + 9.0f * unit(both(p.key, o->key), 24);
        startAside(p, MindAside::Greet, o->key, secs);
        startAside(*o, MindAside::Greet, p.key, secs);
        p.spot = mid + u * 0.48f; o->spot = mid - u * 0.48f;
        p.pair = o->pair = both(p.key, o->key); p.part = 0; o->part = 1;
        release(p); release(*o);
        p.tryst = o->tryst = 0;
        // From here on together, by the plan of the one who waited.
        o->boss = p.key; o->rank = (int)p.crew.size() + 1; o->lane = 1.0f; o->plan.clear(); o->step = p.step + 1; o->phase = 0; o->pace = p.pace;
        p.crew.push_back(o->key);
        ++counts.meets;
        return;
    }
    if (!walkTo(p, p.spot, 1.1f, 0.25f)) return;
    const float c = std::fmod(p.clock + 9.0f * unit(p.seed, 5), 17.0f);
    if (sees && d > 4.0f && d < 13.0f) stand(p, yawTo(o->pos - p.pos), FolkAct::Stand, MindGesture::Wave);
    else if (c < 2.4f) stand(p, s.yaw(), FolkAct::Stand, MindGesture::Watch);
    else stand(p, s.yaw() + 0.5f * std::sin(0.23f * p.clock), idle(p, 8u));
}

// ---- the plan, a step at a time ------------------------------------------------------------------------------------------
void Minds::act(MindPerson& p, float dt) {
    p.clock += dt; p.since += dt; p.age += dt;
    p.quiet = std::max(0.0f, p.quiet - dt);
    p.lookLeft -= dt;
    if (p.lookLeft <= 0.0f) p.looking = false;

    // Somebody is behind a door or on the stairs: nothing stops them there.
    const MindTask* t = p.task();
    const bool caught = (p.loose && p.aside != MindAside::Help) || p.hidden;
    if (p.bid.what != MindBidding::None && p.bid.what != MindBidding::Look && p.bid.what != MindBidding::Hurry && !caught) {
        doBid(p, dt);
        if (p.bid.seconds > 0.0f) return;
        p.bid.what = MindBidding::None;
        p.beat = 0; p.posed = false; p.faces = false; p.gesture = MindGesture::None; p.straight = false;
        p.quiet = 8.0f; p.aside = MindAside::None;
        // Back to it: the walk over again, if one has got away from the place.
        if (!p.boss && t && t->what != MindDo::Go && t->what != MindDo::Round && p.step > 0 && p.plan[(size_t)p.step - 1].what == MindDo::Go && t->place >= 0 && lengthXZ(m_places.at(t->place).at - p.pos) > 2.0f) { release(p); --p.step; }
        p.phase = 0; p.clock = 0.0f;
        return;
    }
    if (p.bid.what == MindBidding::Look || p.bid.what == MindBidding::Hurry) {
        p.bid.seconds -= dt;
        if (p.bid.seconds <= 0.0f) p.bid.what = MindBidding::None;
        else if (p.bid.what == MindBidding::Look) { p.looking = true; p.look = p.bid.target; p.lookLeft = 0.3f; }
    }
    if (p.aside != MindAside::None) {
        if (caught) p.aside = MindAside::None;
        else { doAside(p, dt); return; }
    }
    if (p.boss) {
        MindPerson* boss = find(p.boss);
        if (boss) { follow(p, *boss, dt); return; }
        // Left alone: home.
        p.boss = 0; p.rank = 0;
        p.plan.clear(); p.step = 0; p.phase = 0;
        if (p.hidden || !plan(p, -1)) { p.step = (int)p.plan.size(); hide(p); return; }
    }
    t = p.task();
    if (!t) return;
    const MindTask now = *t;
    switch (now.what) {
    case MindDo::Go: case MindDo::Round: {
        if (p.phase == 0) {
            p.beat = 0;
            bool ok;
            if (now.what == MindDo::Round) {
                const MindSpotOn from = m_net.locate(p.pos, 9.0f);
                ok = m_net.loop(from, now.metres, mix(p.seed, 0x4C4Fu), p.way);
                p.leg = 0; p.goal = from;
            } else ok = begin(p, m_places.at(now.place).on);
            if (!ok) {
                // No way there: leave out what was to be done there too.
                ++counts.lost;
                next(p);
                while (p.task() && p.task()->what != MindDo::Go && p.task()->what != MindDo::Round) { const bool last = p.task()->last; next(p); if (last) break; }
                return;
            }
            p.phase = 1; p.clock = 0.0f;
        }
        p.posed = false; p.gesture = MindGesture::None;
        // Left standing on somebody's stoop: down from it, as the steps go.
        if (p.loose) p.loose = !m_net.free(p.pos, 0.2f); else if (p.stuck > 2.0f && !m_net.free(p.pos, 0.12f)) p.loose = true;
        const bool jog = p.role == MindRole::Jogger && now.what == MindDo::Round;
        float v = jog ? 2.55f + 0.6f * unit(p.seed, 41) : p.pace;
        if (p.late) v *= 1.28f;
        if (m_f.rain > 0.3f && !p.umbrella && !p.old) v *= 1.18f;
        if (p.bid.what == MindBidding::Hurry) v = std::max(v, p.bid.pace);
        p.speed = v;
        p.doing = jog ? "jogs" : p.kerb ? "kerb" : now.what == MindDo::Round ? "round" : "walks";
        if (!p.crew.empty()) company(p);
        // At the kerb: something to do with one's hands when it takes long.
        if (p.kerb && p.still > 1.2f) {
            p.waited += dt;
            if (p.waited > 2.2f && !p.pram && !p.dog && !p.hand) { p.posed = true; p.gesture = MindGesture::None; p.act = idle(p, 11u); if (p.waited < 2.4f) p.since = 0.0f; }
            if (!p.way.empty() && p.leg < (int)p.way.size()) {
                const int k = std::min(p.leg + (m_net.strip(p.way[(size_t)p.leg].strip).kind == MindGround::Crossing ? 0 : 1), (int)p.way.size() - 1);
                const MindLeg& g = p.way[(size_t)k];
                p.faces = true; p.face = yawTo(m_net.strip(g.strip).dir * (g.s1 >= g.s0 ? 1.0f : -1.0f)) + 0.25f * folk::both(p.seed, 47);
            }
        } else { if (!p.kerb) p.waited = std::max(0.0f, p.waited - 3.0f * dt); p.faces = false; }
        if (p.stuck > 7.0f) {
            // Another way; and if that is no better, another plan.
            p.stuck = 0.0f; ++p.beat; ++counts.lost;
            if (now.what == MindDo::Round || p.beat > 2 || !begin(p, m_places.at(now.place).on)) { p.beat = 0; next(p); }
            return;
        }
        if (onWay(p)) { p.beat = 0; next(p); }
        return;
    }
    case MindDo::Enter: doEnter(p, now); return;
    case MindDo::Leave: doLeave(p, now); return;
    case MindDo::Down:  doStairs(p, now, true); return;
    case MindDo::Up:    doStairs(p, now, false); return;
    case MindDo::Queue: doQueue(p, now); return;
    case MindDo::Sit:   doSit(p, now); return;
    case MindDo::Stay:  doStay(p, now); return;
    case MindDo::Bus:   doBus(p, now); return;
    case MindDo::Meet:  doMeet(p, now); return;
    default: next(p); return;
    }
}

} // namespace pm
