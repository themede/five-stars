// What only they do with their bodies, and where their dress hangs. See CityPoliceFigure.h.
//
// The legs and the back come from the folk and the events; the arms are laid over them.
// Dress is made around the body as it was bound, one piece a bone, so a piece needs no
// more than its bone's place and turn.
#include "CityPoliceFigure.h"
#include "CityEventsStage.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
namespace {

struct Doing {
    Body& b;
    const PoliceFigure& f;
    std::vector<PolicePieceAt>& things;
    float s;                                               // a reference length in metres
    void put(PoliceThing w, const Vec3& at, const Quat& q) const { things.push_back({ w, matFromQuatPos(q, at * s) }); }
    // In a closed hand: y of the model along the thumb's side of the fist, z where it points.
    void fist(PoliceThing w, int side, const Vec3& way, const Vec3& up) const {
        const Vec3 z = normalizeSafe(way, Vec3(0, 0, 1)), x = normalizeSafe(cross(up, z), Vec3(1, 0, 0));
        put(w, b.palm(side), quatFromBasis(x, cross(z, x), z));
    }
    Vec3 aim() const { return b.m(f.body.hold); }
    // As far towards it as an arm likes to go.
    Vec3 towards(int side, const Vec3& p, float far_) const { const Vec3 o = b.at(b.r.upperarm[side]); return o + normalizeSafe(p - o, Vec3(0, 0, 1)) * far_; }
};

// ---- lying, kneeling, sitting -------------------------------------------------------------------------
void lie(const Doing& d, bool side) {
    Body& b = d.b;
    const Quat back = Quat::rotX(-HALF_PI), q = side ? Quat::rotZ(1.15f) * back : back;
    b.pelvis(Vec3(0, side ? .19f : .125f, 0), q);
    if (side) {
        b.leg(0, Vec3(-.30f, .07f, .62f), -.3f, -1.2f, Vec3(-1, .1f, 0)); b.leg(1, Vec3(-.20f, .16f, .70f), -.3f, -1.2f, Vec3(-1, .2f, 0));
        b.spine(.22f); b.head(.0f, .30f);
        b.reach(0, Vec3(-.36f, .09f, -.66f), Vec3(-.3f, 0, -1), Vec3(0, 1, 0), Vec3(-1, .9f, .3f)); b.reach(1, Vec3(-.30f, .11f, -.40f), Vec3(-.3f, 0, -1), Vec3(0, -1, 0), Vec3(-1, .5f, .3f));
        return;
    }
    const float breath = .008f * std::sin(b.t * 1.7f);
    b.leg(0, Vec3(-.12f, .075f, .86f), -1.35f, -.35f, Vec3(-.2f, 1, 0)); b.leg(1, Vec3(.17f, .075f, .82f), -1.30f, .45f, Vec3(.3f, 1, 0));
    b.spine(-.02f); b.head(.35f, .02f);
    b.reach(0, Vec3(-.44f, .06f, -.10f), Vec3(-.4f, 0, 1), Vec3(0, -1, 0), Vec3(-1, 0, 0)); b.reach(1, Vec3(.10f, .26f + breath, -.22f), Vec3(-1, 0, .1f), Vec3(0, -1, 0), Vec3(1, .1f, .2f));
}
void kneelOne(const Doing& d) {
    // The right knee on the ground, the left foot flat ahead: up again in a moment.
    Body& b = d.b;
    b.pelvis(Vec3(.02f, .53f, -.05f), Quat::rotX(.12f));
    b.leg(0, Vec3(-.13f, .09f, .32f), 0, -.1f, Vec3(-.15f, .5f, 1)); b.leg(1, Vec3(.13f, .165f, -.40f), 1.25f, .1f, Vec3(.1f, -.9f, 1));
    const Vec3 at = d.f.body.hold.z < 2.0f ? d.aim() : Vec3(0, .45f, .60f);
    b.spine(.34f, .10f * folk::drift(b.t, b.seed + 40, 3.0f, .8f));
    b.lookAt(at, 1.0f);
    // The hands are busy with what lies there.
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), w = .045f * folk::wander(b.t, b.seed + 41u + (uint32_t)i, 1.3f);
        const Vec3 p = b.within(i, Vec3(clampf(at.x, -.25f, .25f) + e * .11f + w, clampf(at.y + .06f, .28f, .9f) + .5f * w, clampf(at.z, .34f, .62f) + w), .54f);
        b.reach(i, p, Vec3(-e * .35f, -.45f, .8f), Vec3(-e * .3f, -1, 0), Vec3(e * .8f, -.4f, -.4f));
    }
}
void press(const Doing& d) {
    // On both knees, the arms straight, the weight from the hips: a hundred to the minute.
    Body& b = d.b;
    const float k = .5f + .5f * std::cos(TWO_PI * 1.75f * b.t);
    b.pelvis(Vec3(0, .50f, -.18f - .01f * k), Quat::rotX(.50f + .07f * k));
    for (int i = 0; i < 2; ++i) b.leg(i, Vec3(Body::sign(i) * .13f, .165f, -.46f), 1.35f, 0, Vec3(Body::sign(i) * .15f, -.8f, 1));
    b.spine(.42f + .05f * k);
    b.head(0, .30f);
    for (int i = 0; i < 2; ++i) b.reach(i, b.within(i, Vec3(Body::sign(i) * .012f, .255f + .035f * (1.0f - k) + .025f * (float)i, .44f), .565f), Vec3(-Body::sign(i) * .75f, 0, .6f), Vec3(0, -1, 0), Vec3(Body::sign(i), .1f, -.2f));
}
void sitGround(const Doing& d) {
    Body& b = d.b;
    const float sway = .05f * folk::drift(b.t, b.seed + 42, 4.0f, 2.0f);
    b.pelvis(Vec3(0, .125f, -.12f), Quat::rotX(-.16f));
    b.leg(0, Vec3(-.15f, .09f, .48f), 0, -.2f, Vec3(-.2f, 1, .2f)); b.leg(1, Vec3(.20f, .09f, .66f), -.3f, .3f, Vec3(.2f, 1, 0));
    b.spine(.34f + sway, sway, sway); b.head(.4f * folk::drift(b.t, b.seed + 43, 5.0f, 1.4f), .05f + sway);
    b.reach(0, Vec3(-.15f, .50f, .28f), Vec3(.2f, -.5f, 1), Vec3(0, -1, 0), b.easy(0)); b.reach(1, Vec3(.36f, .05f, -.12f), Vec3(.6f, 0, .7f), Vec3(0, -1, 0), Vec3(.7f, 0, -1));
}
void astride(const Doing& d) {
    // The hips go with the horse's back; the knees hold.
    Body& b = d.b;
    const float v = d.f.body.speed, w = TWO_PI * d.f.body.travel / (v > 2.4f ? 2.3f : 1.7f), k = saturate(v / 1.2f);
    const float seat = b.m(kMountSeat) + .018f * k * std::sin(2.0f * w) * (v > 2.4f ? 2.2f : 1.0f);
    b.pelvis(Vec3(0, seat, -.06f), Quat::rotX(.03f + .02f * k * std::sin(2.0f * w)));
    for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.leg(i, Vec3(e * .335f, seat - .70f, .10f), -.22f, e * .30f, Vec3(e * .55f, .15f, 1)); }
    b.spine(.03f, 0, .02f * k * std::sin(w));
    b.head(.5f * folk::drift(b.t, b.seed + 44, 5.0f, 1.2f), .03f);
    b.reach(0, Vec3(-.045f, seat + .20f, .36f), Vec3(.2f, 0, 1), Vec3(1, -.2f, 0), Vec3(-.6f, -.8f, -.5f)); b.reach(1, Vec3(.055f, seat + .18f, .33f), Vec3(-.2f, 0, 1), Vec3(-1, -.2f, 0), Vec3(.6f, -.8f, -.5f));
}

// ---- the arms, over legs that stand, walk or run --------------------------------------------------------------
bool arms(const Doing& d) {
    Body& b = d.b;
    const Vec3 at = d.aim(), chest = b.at(b.r.chest);
    switch (d.f.does) {
    case PoliceDo::Radio: {
        const Vec3 mic = b.chest(Vec3(-.115f, .075f, .135f));
        b.head(-.30f, .20f);
        b.reach(0, mic + Vec3(-.02f, -.015f, .035f), Vec3(.45f, .8f, -.25f), Vec3(.3f, .1f, -1), Vec3(-.7f, -1, .15f));
        return true;
    }
    case PoliceDo::Pad: {
        const float w = folk::spell(b.t, b.seed + 45, 3.4f, .75f, .2f), x = .022f * std::sin(b.t * 9.0f) * w;
        const Vec3 pad = chest + Vec3(-.035f, -.16f, .31f);
        b.reach(0, pad + Vec3(-.03f, -.025f, 0), Vec3(.75f, .1f, .55f), Vec3(0, 1, -.15f), b.easy(0));
        d.put(PoliceThing::Pad, pad, Quat::rotX(-.42f));
        const Vec3 tip = pad + Vec3(.01f + x, .012f, .02f * std::sin(b.t * .7f));
        b.reach(1, tip + Vec3(.075f, .065f, -.035f), Vec3(-.7f, -.35f, .5f), Vec3(-.4f, -.8f, .1f), b.easy(1));
        d.put(PoliceThing::Pen, tip, folk::upAlong(normalize(Vec3(.35f, .85f, -.35f))));
        b.head(-.05f + .45f * (1.0f - w), .42f * w);
        return true;
    }
    case PoliceDo::Halt:
        b.reach(1, d.towards(1, chest + Vec3(.02f, .20f, 2.0f), .52f), Vec3(0, 1, .12f), Vec3(0, -.05f, 1), Vec3(.7f, -.7f, 0));
        b.head(0, 0);
        return true;
    case PoliceDo::Point: {
        const Vec3 p = d.towards(1, at, .56f);
        b.reach(1, p, p - b.at(b.r.upperarm[1]), Vec3(-1, -.2f, 0), Vec3(.6f, -.8f, 0));
        b.lookAt(at, .8f);
        return true;
    }
    case PoliceDo::Torch: {
        // Over the shoulder, as they are taught: the light at the eye, the other hand free.
        const Vec3 p = b.at(b.r.head) + Vec3(.20f, -.02f, .15f), way = at - p;
        b.reach(1, p, Vec3(-.35f, .25f, .8f), Vec3(-1, 0, .1f), Vec3(.9f, -.8f, -.1f));
        d.fist(PoliceThing::Torch, 1, way, Vec3(0, 1, 0));
        b.lookAt(at, 1.0f);
        return true;
    }
    case PoliceDo::Stunner: {
        const Vec3 o = chest + Vec3(0, .10f, 0), way = normalizeSafe(at - o, Vec3(0, 0, 1)), p = o + way * .50f;
        b.reach(1, p + Vec3(.012f, 0, 0), way, Vec3(-1, 0, 0), Vec3(.7f, -.7f, 0)); b.reach(0, p + Vec3(-.030f, -.03f, -.015f), way + Vec3(.25f, 0, 0), Vec3(1, .2f, 0), Vec3(-.7f, -.7f, 0));
        d.fist(PoliceThing::Stunner, 1, way, Vec3(0, 1, 0));
        b.lookAt(at, 1.0f);
        return true;
    }
    case PoliceDo::HandsUp:
        for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.reach(i, b.at(b.r.upperarm[i]) + Vec3(e * .16f, .36f, .10f), Vec3(-e * .1f, 1, 0), Vec3(0, 0, 1), Vec3(e, -.4f, 0)); }
        return true;
    case PoliceDo::Cuffed:
        for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.reach(i, b.at(b.r.pelvis) + Vec3(e * .045f, .035f, -.185f), Vec3(-e * .4f, -1, -.1f), Vec3(0, 0, -1), Vec3(e * .8f, .1f, -1)); }
        d.put(PoliceThing::Cuffs, b.at(b.r.pelvis) + Vec3(0, .105f, -.185f), Quat::identity());
        b.head(.25f * folk::drift(b.t, b.seed + 46, 4.0f, 1.0f), .22f);
        return true;
    case PoliceDo::Lead:
        b.reach(1, chest + Vec3(.10f, -.08f, .42f), Vec3(-.2f, .1f, 1), Vec3(-1, 0, 0), b.easy(1));
        return true;
    case PoliceDo::Pull: {
        const float k = .03f * std::sin(b.t * 13.0f);
        for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.reach(i, chest + Vec3(e * .13f, -.03f + e * k, .43f + k), Vec3(-e * .2f, .1f, 1), Vec3(-e, -.2f, 0), Vec3(e * .8f, -.7f, -.2f)); }
        return true;
    }
    case PoliceDo::Litter:
        for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.reach(i, Vec3(e * .27f, b.m(.76f), .10f), Vec3(-e * .1f, -1, .2f), Vec3(-e, 0, 0), Vec3(e * .4f, 0, -1)); }
        return true;
    case PoliceDo::Carry:
        b.reach(1, b.at(b.r.upperarm[1]) + Vec3(.075f, -.545f, .02f), Vec3(-.05f, -1, 0), Vec3(-1, 0, 0), Vec3(.5f, 0, -1));
        d.put(PoliceThing::Case, b.palm(1) + Vec3(0, -.305f, 0), Quat::identity());
        return true;
    case PoliceDo::Salute:
        b.reach(1, b.at(b.r.head) + Vec3(.115f, .085f, .085f), Vec3(-.75f, .55f, .1f), Vec3(-.2f, -.75f, .3f), Vec3(1, -.15f, .1f));
        return true;
    case PoliceDo::Knock: {
        const float k = std::max(0.0f, std::sin(TWO_PI * 2.6f * b.t));
        b.reach(1, b.at(b.r.upperarm[1]) + Vec3(-.03f, .04f, .36f + .06f * k), Vec3(-.1f, 1, .15f - .5f * k), Vec3(0, .1f, -1), Vec3(.6f, -1, 0));
        return true;
    }
    case PoliceDo::Belt:
        for (int i = 0; i < 2; ++i) { const float e = Body::sign(i); b.reach(i, b.at(b.r.pelvis) + Vec3(e * .135f, .075f, .150f), Vec3(-e * .55f, -.8f, 0), Vec3(0, 0, -1), Vec3(e, .1f, -.35f)); }
        return true;
    case PoliceDo::Wrench: {
        // Both hands on the bar, walking it round a quarter at a time.
        const float a = .9f * std::sin(b.t * 2.2f);
        const Vec3 c = Vec3(clampf(at.x, -.2f, .2f), clampf(at.y, .8f, 1.0f), clampf(at.z, .36f, .46f)), bar(std::cos(a), 0, -.55f * std::sin(a));
        b.spine(.30f, .25f * a); b.lookAt(c, 1.0f);
        for (int i = 0; i < 2; ++i) b.grip(i, c + bar * (Body::sign(i) * .17f), normalizeSafe(bar, Vec3(1, 0, 0)), b.easy(i));
        const Vec3 x = normalizeSafe(bar, Vec3(1, 0, 0));
        d.put(PoliceThing::HoseKey, c, quatFromBasis(x, Vec3(0, 1, 0), cross(x, Vec3(0, 1, 0))));
        return true;
    }
    case PoliceDo::Comfort:
        b.reach(1, chest + Vec3(.05f, .03f, .46f), Vec3(-.1f, -.15f, 1), Vec3(0, -1, 0), b.easy(1));
        b.head(.1f, .08f);
        return true;
    default: return false;
    }
}

// ---- dress --------------------------------------------------------------------------------------------------
struct Hung { PoliceThing what; int bone; float side; };
void dress(const PoliceFigure& f, const FolkPose& p, std::vector<PolicePieceAt>& out) {
    const HumanRig& r = folkRig();
    const Mat4 size = matScale(Vec3(p.scale, p.scale, p.scale));
    auto on = [&](PoliceThing w, int bone) { out.push_back({ w, size * matFromQuatPos(p.pose.worldRot[(size_t)bone], p.pose.worldPos[(size_t)bone] * p.scale) }); };
    auto pair = [&](PoliceThing w, const int* bones) { on(w, bones[0]); on(w, bones[1]); };
    typedef PoliceThing T;
    switch (f.wear) {
    case PoliceWear::Plain: if ((f.body.seed >> 5 & 3u) == 0 && f.does != PoliceDo::Lie) on(T::KnitCap, r.head); return;
    case PoliceWear::Officer: case PoliceWear::OfficerVest: case PoliceWear::Sergeant:
        on(f.wear == PoliceWear::Sergeant ? T::CapWhite : T::Cap, r.head); on(T::Badge, r.chest); on(T::RadioMic, r.chest); on(T::Belt, r.pelvis);
        if (f.wear == PoliceWear::Sergeant) pair(T::Chevron, r.upperarm);
        if (f.wear == PoliceWear::OfficerVest && !f.vest) on(T::VestBlue, r.chest);
        pair(T::Boot, r.foot); pair(T::Toecap, r.toe);
        break;
    case PoliceWear::Rider: on(T::RideHelmet, r.head); on(T::Badge, r.chest); on(T::RadioMic, r.chest); on(T::Belt, r.pelvis); pair(T::LegStripe, r.calf); pair(T::Boot, r.foot); pair(T::Toecap, r.toe); break;
    case PoliceWear::Warden: on(T::WardenCap, r.head); on(T::VestHi, r.chest); on(T::Belt, r.pelvis); pair(T::Boot, r.foot); pair(T::Toecap, r.toe); return;
    case PoliceWear::Tow: on(T::KnitCap, r.head); on(T::VestHi, r.chest); pair(T::Boot, r.foot); pair(T::Toecap, r.toe); return;
    case PoliceWear::Medic: on(T::VestMedic, r.chest); on(T::MedicPack, r.chest); pair(T::StripeLow, r.lowerarm); pair(T::LegStripe, r.calf); pair(T::Boot, r.foot); pair(T::Toecap, r.toe); break;
    case PoliceWear::Fireman: case PoliceWear::FireChief:
        on(f.wear == PoliceWear::FireChief ? T::FireHelmetChief : T::FireHelmet, r.head); on(T::CoatFront, r.chest); on(T::CoatSkirt, r.pelvis); on(T::AirBottle, r.chest);
        pair(T::StripeUp, r.upperarm); pair(T::StripeLow, r.lowerarm); pair(T::LegStripe, r.calf); pair(T::Boot, r.foot); pair(T::Toecap, r.toe);
        return;
    default: return;
    }
    if (f.vest) on(T::VestHi, r.chest);
}
}

void policePose(const PoliceFigure& f, double seconds, FolkPose& out, std::vector<EventPiece>& held, std::vector<PolicePieceAt>& things) {
    things.clear();
    held.clear();
    const bool whole = f.mounted || (f.does >= PoliceDo::Kneel && f.does < PoliceDo::Count);
    if (!whole) eventPose(f.body, seconds, out, held);
    FolkWho who;
    who.seed = f.body.seed; who.scale = f.body.scale;
    const float t = (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(f.body.seed, 77);
    if (whole || f.does != PoliceDo::Nothing) {
        if (whole) { out.items = 0; out.scale = f.body.scale; }
        Body b(out, t, who, f.body.fit);
        const Doing d{ b, f, things, f.body.scale };
        if (whole) switch (f.does) {
        case PoliceDo::Kneel: kneelOne(d); break;
        case PoliceDo::Press: press(d); break;
        case PoliceDo::Lie: case PoliceDo::LieSide: lie(d, f.does == PoliceDo::LieSide); break;
        case PoliceDo::SitGround: sitGround(d); break;
        default: astride(d); arms(d); break;
        } else { out.items = 0; arms(d); }
    }
    if (f.held != PoliceThing::Count && f.does != PoliceDo::Carry) {
        // Something carried in passing: it hangs from the right hand.
        FolkWho same = who;
        Body b(out, t, same, f.body.fit);
        const Doing d{ b, f, things, f.body.scale };
        if (f.held == PoliceThing::Hook) d.put(f.held, b.palm(1), Quat::rotX(.25f)); else d.put(f.held, b.palm(1), b.handRot(1));
    }
    dress(f, out, things);
}

} // namespace pm
