// =============================================================================
//  punch_lab.h - one strike, frame by frame, as a list of finished poses.
//
//  The person is wired the way the game wires the player: gait, fists, reaction,
//  the meeting of fists and skin. punch_anatomy.cpp measures what comes out,
//  punch_view.cpp photographs the very same frames.
// =============================================================================
#pragma once
#include "touch_fist_bout.h"
#include "../src/anim/TrunkClear.h"

namespace pm {

struct PunchCase {
    int       hand   = 1;
    PunchKind kind   = PunchKind::Cross;
    bool      guard  = false;           // thrown from the guard, else from hanging arms
    float     foe    = 0.0f;            // metres between the feet, 0 = at thin air
    float     height = 1.82f, build = 0.15f, foeHeight = 1.79f;
    float     hz     = 60.0f;
    float     look   = 0.0f;            // up or down, the y of the direction
    float     lead   = 0.10f;           // seconds kept before the button
    float     length = 0.90f;           // ... and after it
};

struct PunchFrame {
    float t = 0.0f;                     // since the button
    Pose  pose, foe;
    float w[2] = { 0, 0 }, clench[2] = { 0, 0 };
    ArmPhase phase[2] = { ArmPhase::Idle, ArmPhase::Idle };
    BodyShape shape;
    bool  hit = false;                  // landed in this frame
    Part  part = Part::Chest;
};

struct PunchFilm {
    HumanRig rig, foeRig;
    std::vector<PunchFrame> f;
    bool thrown = false;
    int  impact = -1;                   // the frame of the hit, else the furthest out
};

inline PunchFilm filmPunch(const PunchCase& c) {
    PunchFilm out;
    Bout w;
    w.sc.dt = 1.0f / c.hz;
    w.falling = false;
    w.add(c.height, Vec3(), 0.0f, c.build, 3u);
    if (c.foe > 0.0f) {
        w.add(c.foeHeight, Vec3(0, 0, c.foe), PI, 0.0f, 9u);
        w.b[0]->foe = 1;
        w.sc.parting = TouchParting::None;
    }
    TouchPerson& me = w.sc[0];
    const Vec3 look = normalize(Vec3(0, c.look, 1));
    w.b[0]->cover = c.guard;
    if (c.foe <= 0.0f) w.sc.before = [&](float) {       // the stage drops the guard of whoever has nobody to fight
        me.fists.setGuard(c.guard);
        me.fists.setTarget(true, look);
    };
    const auto step = [&] { w.step(); };
    const auto keep = [&](float t) {
        PunchFrame f;
        f.t = t; f.pose = me.pose; f.shape = me.shape;
        if (w.sc.count() > 1) f.foe = w.sc[1].pose;
        for (int i = 0; i < 2; ++i) { f.clench[i] = me.fists.clenched(i); f.phase[i] = me.fists.phase(i); }
        for (const FistHit& h : w.hits) if (h.by == 0) { f.hit = true; f.part = h.part; }
        out.f.push_back(std::move(f));
    };
    out.rig.build(me.rig.plan);
    if (w.sc.count() > 1) out.foeRig.build(w.sc[1].rig.plan);
    // The other hand first, so that this one is next: only its number matters.
    for (int i = 0; i < (int)(1.4f * c.hz); ++i) step();
    if (me.fists.nextHand() != c.hand) {
        me.fists.punch(1 - c.hand, PunchKind::Jab);
        for (int i = 0; i < (int)(1.6f * c.hz); ++i) step();
    }
    const int before = (int)(c.lead * c.hz), after = (int)(c.length * c.hz);
    for (int i = -before; i < after; ++i) {
        if (i == 0) {
            if (c.foe > 0.0f) {
                w.b[0]->st.plan = c.kind;
                out.thrown = fistThrow(w.b[0]->st, me.fists, me.rig, me.pose, 0.0f, w.shapeNow(1), true, &look);
            } else out.thrown = me.fists.punch(c.hand, c.kind);
        }
        step();
        keep((float)i / c.hz);
    }
    float far = 0.0f;
    for (int i = 0; i < (int)out.f.size(); ++i) {
        const PunchFrame& f = out.f[(size_t)i];
        if (f.hit) { out.impact = i; break; }
        const float d = f.pose.worldPos[(size_t)me.rig.handEnd[c.hand]].z;
        if (f.phase[c.hand] != ArmPhase::Idle && d > far) { far = d; out.impact = i; }
    }
    return out;
}

// ---------------------------------------------------------------------------
//  The joints of one arm of a finished pose, in degrees and centimetres.
// ---------------------------------------------------------------------------
struct ArmAngles {
    float flex = 0;         // elbow: 0 straight, minus = bent the wrong way
    float side = 0;         // elbow: out of the plane of its hinge
    float pron = 0;         // hand against the elbow about the forearm: + palm down, - palm up
    float cuff = 0;         // ... the part of it that is taken at the wrist
    float wrist = 0;        // hand against the forearm, any way
    float turn = 0;         // upper arm about its own length: + inwards
    float across = 0;       // upper arm past straight ahead, towards the other shoulder
    float behind = 0;       // upper arm behind the back
    float raise = 0;        // upper arm from hanging
    float girdle = 0;       // collar bone from its rest
    float line = 0;         // shoulder - knuckles against the forearm
    float inTrunk = 0, inHead = 0, inArm = 0;   // cm
};

inline float twistOf(const Quat& q) {       // about Y, the length of the bone
    return wrapPi(2.0f * std::atan2(q.y, q.w)) / DEG2RAD;
}
inline Vec3 atBone(const Pose& p, int b) { return p.worldPos[(size_t)b]; }

inline ArmAngles armAngles(const HumanRig& r, const Pose& p, const BodyShape& s, int h) {
    ArmAngles a;
    const float sd = h ? 1.0f : -1.0f;      // twist and side are mirrored on the left
    const auto R = [&](int b) { return p.worldRot[(size_t)b]; };
    const Vec3 S = atBone(p, r.upperarm[h]), E = atBone(p, r.lowerarm[h]), W = atBone(p, r.hand[h]), K = atBone(p, r.handEnd[h]);
    const Vec3 fore = normalize(W - E), fist = normalize(K - W);
    const Vec3 f = rotate(conjugate(R(r.upperarm[h])), fore);
    a.flex = std::atan2(f.z, -f.y) / DEG2RAD;
    a.side = std::asin(clampf(f.x * sd, -1, 1)) / DEG2RAD;
    // Take the hinge out: what is left of the elbow is a turn about the forearm.
    const Quat hinge = Quat::rotX(-a.flex * DEG2RAD);
    const Quat el = conjugate(R(r.upperarm[h])) * R(r.lowerarm[h]);
    const float t1 = twistOf(conjugate(hinge) * el);
    const float t2 = twistOf(conjugate(R(r.lowerarm[h])) * R(r.hand[h]));
    a.cuff = -t2 * sd;
    a.pron = -(t1 + t2) * sd;
    a.wrist = std::acos(clampf(dot(fore, fist), -1, 1)) / DEG2RAD;
    const Quat body = conjugate(R(r.chest));
    const Quat up = body * R(r.upperarm[h]);
    const Vec3 u = rotate(up, Vec3(0, -1, 0));
    a.turn = -twistOf(up) * sd;
    a.raise = std::acos(clampf(-u.y, -1, 1)) / DEG2RAD;
    const float flat = std::sqrt(u.x * u.x + u.z * u.z);
    if (flat > 0.30f) {
        const float yaw = std::atan2(-u.x * sd, u.z) / DEG2RAD;     // 0 ahead, + across the chest, -90 out
        a.across = std::max(0.0f, yaw > 160 ? 0 : yaw);
        a.behind = std::max(0.0f, u.z < 0 ? std::asin(clampf(-u.z, 0, 1)) / DEG2RAD : 0);
    }
    const Quat cl = conjugate(R(r.chest)) * R(r.clav[h]);
    a.girdle = 2.0f * std::acos(clampf(std::fabs(cl.w), 0, 1)) / DEG2RAD;
    a.line = std::acos(clampf(dot(normalizeSafe(K - S, fore), fore), -1, 1)) / DEG2RAD;

    const TrunkClear trunk(r, p);
    const float k = r.scale;
    const float in[4] = { trunk.inside(lerp(S, E, 0.90f), 0.040f * k), trunk.inside(E, 0.042f * k),
                          trunk.inside(lerp(E, W, 0.5f), 0.040f * k), trunk.inside(W, 0.032f * k) };
    for (float x : in) a.inTrunk = std::max(a.inTrunk, x * 100.0f);
    a.inTrunk = std::max(a.inTrunk, 100.0f * trunk.inside(lerp(W, K, 0.7f), 0.034f * k));
    const TouchCap& head = s.at(Part::Head);
    for (Part q : { Part::HandL, Part::ForearmL, Part::UpperArmL })
        a.inHead = std::max(a.inHead, 100.0f * touchCaps(s.at(sided(q, h)), head).depth);
    for (Part q : { Part::HandL, Part::ForearmL })
        for (Part o : { Part::HandL, Part::ForearmL })
            a.inArm = std::max(a.inArm, 100.0f * touchCaps(s.at(sided(q, h)), s.at(sided(o, 1 - h))).depth);
    return a;
}

} // namespace pm
