// anatomy_bend.cpp - do the helper bones of the arm (forge/lib/anatomy/arm_bend.inl) hold in every pose?
// Build: forge\build.bat tests   Run: build\forge\forge_test_anatomy_bend.exe   (needs no body: a second)
#include "../lib/anatomy/person.h"
namespace anat {
#include "../lib/anatomy/arm_bend.inl"
}
using namespace anat;
static int fails = 0;
static void ok(bool good, const char* what, float v) { printf("  %s %-58s %.4f\n", good ? "ok  " : "FAIL", what, v); fails += !good; }
static float apart(const Quat& a, const Quat& b) { const float d = std::fabs(a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w); return 2*std::acos(std::min(1.f, d)); }
int main() {
    const float D = kPi/180; HumanRig g; g.build(); const Skeleton& sk = g.skel;
    // Shares: never negative, always one, no jump.
    float low = 1, off = 0, jump = 0; for (int j = -8; j <= 8; ++j) { armbend::Shares was{}; for (int i = -100; i <= 900; ++i) {
        const armbend::Shares s = armbend::shares(i*.001f, j*.01f); const float v[6] = {s.upper,s.elbow,s.lower,s.turn,s.wrist,s.hand}, w[6] = {was.upper,was.elbow,was.lower,was.turn,was.wrist,was.hand}; float sum = 0;
        for (int k = 0; k < 6; ++k) { low = std::min(low, v[k]); sum += v[k]; if (i > -100) jump = std::max(jump, std::fabs(v[k] - w[k])); } off = std::max(off, std::fabs(sum - 1)); was = s; } }
    ok(low >= 0, "smallest share", low); ok(off < 1e-5f, "shares make up one, error", off); ok(jump < .05f, "largest step of a share over 1 mm", jump);
    float back = 0; for (int j = -10; j <= 10; ++j) for (int i = 1; i <= 100; ++i) back = std::max(back, armbend::shoulder((i-1)*.01f, j*.01f) - armbend::shoulder(i*.01f, j*.01f));
    ok(back < 1e-5f && armbend::shoulder(0,0) == 0 && std::fabs(armbend::shoulder(1,0) - 1) < 1e-5f, "share of the shoulder only grows, 0 to 1", back);
    // Every pose of the arm in steps of one degree: helpers turn as little as the arm, unit, no number that is none.
    for (int side = 0; side < 2; ++side) for (int way = 0; way < 3; ++way) {
        const float m = side ? 1.f : -1.f; armbend::Place was[armbend::kHelpers]; float worst = 0, unit = 0, half = 0;
        const int from = way == 2 ? -90 : -20, to = way == 0 ? 210 : way == 1 ? 175 : 90;
        for (int a = from; a <= to; ++a) { Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk); auto turn = [&](int b, const Quat& q) { p.setWorldRot(sk, b, q*p.worldRot[b]); p.computeWorld(sk); };
            if (way == 0) turn(g.upperarm[side], Quat::rotZ(m*a*D)); if (way == 1) turn(g.upperarm[side], Quat::rotX(-a*D)); if (way == 2) turn(g.hand[side], Quat::rotY(a*D));
            armbend::Place q[armbend::kHelpers]; armbend::places(g, p, side, q);
            for (int k = 0; k < armbend::kHelpers; ++k) { const Quat& r = q[k].rot; const float l = std::sqrt(r.x*r.x + r.y*r.y + r.z*r.z + r.w*r.w); unit = std::max(unit, l == l ? std::fabs(l - 1) : 9.f); if (a > from) worst = std::max(worst, apart(r, was[k].rot)); was[k] = q[k]; }
            if (way < 2) half = std::max(half, apart(q[armbend::kDeltoid].rot, p.worldRot[g.upperarm[side]])); }
        const char* names[3] = {"arm to the side, -20 to 210", "arm forward, -20 to 175", "forearm turned, -90 to 90"}; printf(" %s, %s\n", side ? "left" : "right", names[way]);
        ok(worst < 1.6f*D, "largest step of a helper over one degree, rad", worst); ok(unit < 1e-3f, "length of the turns, error", unit); if (way < 2) ok(half < 71*D, "between the last helper and the arm, rad", half); }
    printf("%d failed\n", fails); return fails != 0;
}
