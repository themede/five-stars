// anatomy_move.cpp - the rules of trunk_move.inl: shoulder blade, breath, folds.
// Build: forge\build.bat tests   Run: build\forge\forge_test_anatomy_move.exe
// Rules only, no mesh: nothing jumps, both sides are alike, at rest nothing moves, wild poses give numbers.
#include <cstdio>
#include "../lib/anatomy/anatomy.h"
namespace anat {
#include "../lib/anatomy/trunk_move.inl"
}
using namespace anat;
static int fails = 0;
static void ok(bool good, const char* what, float v) { printf("%s %s (%.4f)\n", good ? "[ ok ]" : "[FAIL]", what, v); fails += !good; }
static bool number(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
static HumanRig g;
struct Stand { float arm[2] = {0,0}, swing = 0, bend = 0, turn = 0, hip = 0; };
static Pose posed(const Stand& s) {
    const Skeleton& sk = g.skel; Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    auto turn = [&](int b, const Quat& q) { p.setWorldRot(sk, b, q*p.worldRot[b]); p.computeWorld(sk); };
    for (int b : { g.spine1, g.spine2, g.chest }) turn(b, Quat::rotY(s.turn/3)*Quat::rotX(s.bend/3));
    for (int i = 0; i < 2; ++i) { turn(g.upperarm[i], Quat::rotY((i ? -1.f : 1.f)*s.swing)*Quat::rotZ((i ? 1.f : -1.f)*s.arm[i])); turn(g.thigh[i], Quat::rotX(-s.hip)); }
    return p;
}
static Vec3 withBlade(const Pose& p, int side, const Vec3& v) { const auto b = trunkmove::blade(g, p, side); return b.joint + rotate(b.rot, v - b.bind); }
int main() {
    g.build(); const float D = kPi/180; const Vec3 tip(.095f,1.305f,-.096f), root(.080f,1.425f,-.092f);
    auto side = [](Vec3 v, int s) { if (!s) v.x = -v.x; return v; };
    { const Pose p = posed({}); float far_ = 0; for (int s = 0; s < 2; ++s) for (const Vec3& v : { tip, root }) far_ = std::max(far_, length(withBlade(p, s, side(v,s)) - side(v,s))); ok(far_ < 1e-4f, "arms down: the blade is where it was made", far_); }
    { float step = 0, odd = 0; Vec3 was; for (int a = 0; a <= 178; ++a) { Stand s; s.arm[0] = s.arm[1] = a*D; const Pose p = posed(s); const Vec3 r = withBlade(p, 1, tip), l = withBlade(p, 0, side(tip,0)); odd = std::max(odd, length(r - side(l,0))); if (a) step = std::max(step, length(r - was)); was = r; }
      ok(step < .0025f, "a degree of the arm moves the tip of the blade by at most 2.5 mm", step); ok(odd < 1e-4f, "left and right alike", odd); ok(was.x > tip.x + .06f && was.x < tip.x + .13f, "arm straight up: the tip has gone round the ribs", was.x - tip.x); }
    { bool good = true; float most = 0; for (int i = 0; i < 20000; ++i) { auto r = [&](int k) { const uint32_t h = (uint32_t)(i*7 + k)*2654435761u; return ((h >> 8) % 20001)/10000.f - 1; }; Stand s; s.arm[0] = r(0)*kPi; s.arm[1] = r(1)*kPi; s.swing = r(2)*kPi; s.bend = r(3)*1.6f; s.turn = r(4)*1.4f; s.hip = r(5)*2.4f; const Pose p = posed(s);
      for (int k = 0; k < 2; ++k) { const Vec3 v = withBlade(p, k, side(tip,k)); good &= number(v); most = std::max(most, length(v - p.worldPos[g.chest])); } const float f = trunkmove::foldOf(g, p); good &= f >= 0 && f <= 1; } ok(good && most < .45f, "20000 wild poses: always a number, the blade stays at the back", most); }
    { ok(trunkmove::foldOf(g, posed({})) == 0, "upright: no fold", 0); Stand s; s.hip = 88*D; const float sit = trunkmove::foldOf(g, posed(s)); s.bend = 45*D; const float bent = trunkmove::foldOf(g, posed(s)); ok(sit > .3f && sit < .6f && bent == 1, "sitting folds by half, bent over the lap wholly", sit); s = {}; s.bend = -25*D; ok(trunkmove::foldOf(g, posed(s)) == 0, "bent back: no fold", 0); }
    { float jump = 0, top = 0; for (int way = 0; way < 4; ++way) { float was = 0; for (int a = 0; a <= 175; ++a) { const Skeleton& sk = g.skel; Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk); const Quat q = way == 0 ? Quat::rotX(-a*D) : way == 1 ? Quat::rotX(a*D) : way == 2 ? Quat::rotZ(a*D) : Quat::rotY(.8f)*Quat::rotZ(a*D); for (int i = 0; i < 2; ++i) { p.setWorldRot(sk, g.thigh[i], q); p.computeWorld(sk); } const float f = trunkmove::foldOf(g, p); if (a) jump = std::max(jump, std::fabs(f - was)); was = f; top = std::max(top, f); } } ok(jump < .06f && top > .4f, "legs kicked forwards, back, sideways: the fold never jumps", jump); }
    // the fields themselves: no jump, alike on both sides, nothing where the trunk ends
    for (int f = 0; f < 2; ++f) for (float fat : { 0.f, .3f, 1.f, 2.f }) { trunkmove::Of o; o.female = f != 0; o.fat = fat; o.age = fat > 1 ? 80.f : 30.f; float steep = 0, odd = 0, out = 0; bool good = true; const float h = .002f;
        for (float y = .80f; y < 1.60f; y += .004f) for (float z = -.20f; z < .28f; z += .02f) for (float x = -.22f; x < .22f; x += .01f) { const Vec3 p(x,y,z); for (int k = 0; k < 2; ++k) { auto at = [&](const Vec3& q) { return k ? trunkmove::breath(o,q,1) : trunkmove::fold(o,q,1); }; const Vec3 d = at(p), m = at(Vec3(-x,y,z)); good &= number(d); odd = std::max(odd, length(d - Vec3(-m.x,m.y,m.z))); steep = std::max(steep, length(at(Vec3(x,y+h,z)) - d)/h); if (y < .86f || y > 1.54f) out = std::max(out, length(d)); } }
        char t[160]; snprintf(t, sizeof t, "%s, fat %.1f: smooth, even, nothing below the hips or above the collar", f ? "woman" : "man", fat); ok(good && steep < .95f && odd < 1e-5f && out < 1e-5f, t, steep); }
    { trunkmove::Of o; ok(length(trunkmove::breath(o, Vec3(.05f,1.3f,.1f), 0)) == 0, "breathed out: nothing moves", 0); }
    printf("%d failed\n", fails); return fails != 0;
}
