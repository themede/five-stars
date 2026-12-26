// The helicopter: sees over roofs, and nothing under them. See CityPoliceWorks.h.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {

void PoliceWorks::airStep() {
    copterWas = copter;
    copterSees = false;
    const bool wanted = (stance == PoliceStance::Hunt || stance == PoliceStance::Search) && (level >= 5 || (level == 4 && hunt > 10.0f));
    const float weather = std::max(feed.fog, std::max(feed.snow, feed.rain * .7f));
    if (!copterUp) {
        if (!wanted || weather > .75f) { copterFor = 0.0f; return; }
        if ((copterFor += kDt) < 7.0f) return;
        // From over the river, so that it is heard before it is seen.
        const float a = rnd(0.0f, 2.0f * PI);
        copter = PoliceCopter();
        copter.pos = last + Vec3(std::sin(a) * 420.0f, 0, std::cos(a) * 420.0f);
        copter.pos.y = std::max(130.0f, ground.highest(copter.pos, 30.0f) + 45.0f);
        copter.yaw = policeYaw(copter.pos, last);
        beamAt = last;
        copterWas = copter; copterUp = true; copterLeaves = false; copterFor = copterSay = 0.0f; copterBlind = 99.0f;
        onAir(PoliceSay::AirCopterUp, -1, last, lastVel);
        return;
    }
    copterFor += kDt;
    if (!wanted && stance != PoliceStance::Cuffs) copterLeaves = true;
    if (wanted && copterLeaves && lengthXZ(copter.pos - last) < 300.0f) copterLeaves = false;
    // Round and round over him, a little ahead; in a wide slow circle when it has lost him.
    // After a car it flies along the street above it: a circle would be left behind.
    const float round = feed.driving ? 14.0f : copterBlind < 3.0f ? 34.0f : 48.0f, w = copterBlind < 3.0f ? .16f : .22f;
    const float a = (float)std::fmod(t * (double)w, 2.0 * 3.14159265358979);
    Vec3 to = last + lastVel * (feed.driving ? 1.5f + std::min(blind, 4.0f) : std::min(blind, 2.0f)) + Vec3(std::sin(a) * round, 0, std::cos(a) * round);
    if (copterLeaves) to = copter.pos + normalizeSafe(Vec3(copter.pos.x - you.x, 0, copter.pos.z - you.z), Vec3(1, 0, 0)) * 150.0f;
    // Over whatever stands under it now and on its way.
    if ((steps % 6) == 0) { copterFloor = 0.0f; for (float s : { 0.0f, 1.2f, 2.6f, 4.0f }) copterFloor = std::max(copterFloor, ground.highest(copter.pos + copter.vel * s, 24.0f)); }
    to.y = std::max(copterFloor + 22.0f, copterLeaves ? 150.0f : 52.0f);
    Vec3 want = (to - copter.pos) * .45f;
    const float flat = lengthXZ(want);
    if (flat > 38.0f) want = Vec3(want.x * 38.0f / flat, want.y, want.z * 38.0f / flat);
    // A tower ahead and not yet high enough: up first, then on.
    if (copter.pos.y < copterFloor + 9.0f) { want.x *= .12f; want.z *= .12f; }
    want.y = clampf(want.y * 2.4f, -7.0f, 20.0f);
    const Vec3 acc = (want - copter.vel) * .9f;
    const float g = length(acc);
    copter.vel += acc * (g > 8.0f ? 8.0f / g : 1.0f) * kDt;
    copter.pos += copter.vel * kDt;
    // It leans the way it is pushed, and looks where it goes or, slowly, at what it lights.
    const Vec3 at = lengthXZ(copter.vel) > 9.0f ? copter.pos + copter.vel : last;
    copter.yaw = wrapPi(copter.yaw + clampf(wrapPi(policeYaw(copter.pos, at) - copter.yaw), -.7f * kDt, .7f * kDt));
    const Vec3 fwd(std::sin(copter.yaw), 0, std::cos(copter.yaw)), right(fwd.z, 0, -fwd.x);
    copter.pitch = moveTowards(copter.pitch, clampf(.022f * dot(acc, fwd) + .005f * dot(copter.vel, fwd), -.3f, .3f), .5f * kDt);
    copter.roll = moveTowards(copter.roll, clampf(.03f * dot(acc, right), -.35f, .35f), .5f * kDt);
    copter.spin = (float)std::fmod((double)copter.spin + 41.0 * kDt, 2.0 * 3.14159265358979);
    copter.light = night() || feed.fog > .3f;
    // The light goes after him as a hand moves it, not at once.
    if (!copterLeaves) {
        Vec3 aim = copterBlind < .6f ? you : last + Vec3(std::sin((float)std::fmod(t, 600.0) * .55f), 0, std::cos((float)std::fmod(t, 600.0) * .37f)) * std::min(24.0f, 4.0f + 1.5f * copterBlind);
        aim.y = 0.0f;
        const Vec3 d = aim - beamAt;
        const float away = length(d), most = (feed.driving ? 30.0f : 13.0f) * kDt;
        beamAt += d * (away > most ? most / away : 1.0f);
    }
    copter.beam = landUp(beamAt);                      // relief: it flies in the game, not on the plan; the light falls on the slope
    if (!copterLeaves) {
        // By day the whole street under it, by night only what is in the light.
        const float away = lengthXZ(copter.pos - you), reach_ = night() ? 0.0f : feed.driving ? 75.0f : 42.0f;
        const bool in = lengthXZ(beamAt - you) < (feed.driving ? 10.0f : 6.5f) || away < reach_;
        const bool sees = in && away < 130.0f && you.y > -.6f && youRoom < 0 && (steps % 4 == 0 ? (copterHas = ground.shown(landDown(copter.pos), you) > 0.0f && !underTree(you)) : copterHas);
        if (sees && (copterBlind < 4.0f || wouldKnow(20.0f) || lengthXZ(youVel) > 3.0f)) {
            if (copterBlind > 6.0f && copterSay <= 0.0f) { onAir(PoliceSay::AirCopterSee, -1, you, youVel); copterSay = 14.0f; }
            copterBlind = 0.0f; copterSees = true;
        } else {
            const float was = copterBlind;
            copterBlind += kDt;
            if (was < 4.0f && copterBlind >= 4.0f && copterSay <= 6.0f) { onAir(PoliceSay::AirCopterLost, -1, last, lastVel); copterSay = 14.0f; }
        }
    }
    copterSay = std::max(0.0f, copterSay - kDt);
    if (copterLeaves && lengthXZ(copter.pos - you) > 420.0f) { copterUp = false; copterFor = -25.0f; }
}
bool PoliceWorks::underTree(const Vec3& p) const {
    for (const Vec3& c : crowns) if (sq(c.x - p.x) + sq(c.z - p.z) < sq(c.y)) return true;
    return false;
}

} // namespace pm
