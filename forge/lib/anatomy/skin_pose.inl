// skin_pose.inl - the poses the skin is looked at and tested in, and the bending
// itself the way the game does it. Included inside `namespace anat` by the recipe
// and the test, after skin.h.
namespace bent {
enum { kBind, kOpened, kSit, kReach, kCrouch, kRun, kPoses };
inline const char* name(int k) { static const char* n[] = { "bind", "open", "sit", "reach", "crouch", "run" }; return n[k]; }
// Every matrix the mesh's bones can name, for one pose. Fingers follow the hand
// unless `fist` closes them, 0..1.
inline std::vector<Mat4> palette(const HumanRig& g, int kind, bool woman, float fist = 0, skin::Bends* bends = nullptr) {
    const Skeleton& sk = g.skel; Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk); const float D = kPi/180;
    auto turn = [&](int bone, const Quat& q) { p.setWorldRot(sk, bone, q*p.worldRot[bone]); p.computeWorld(sk); };
    for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f;
        if (kind == kOpened) { turn(g.upperarm[i], Quat::rotZ(s*skin::kArmOut)); turn(g.thigh[i], Quat::rotZ(s*skin::kLegOut)); }
        if (kind == kSit)    { turn(g.thigh[i], Quat::rotZ(s*8*D)*Quat::rotX(-88*D)); turn(g.calf[i], Quat::rotX(92*D)); turn(g.upperarm[i], Quat::rotZ(s*14*D)*Quat::rotX(-38*D)); turn(g.lowerarm[i], Quat::rotX(-82*D)); turn(g.hand[i], Quat::rotX(18*D)); }
        if (kind == kReach)  { turn(g.clav[i], Quat::rotZ(s*22*D)); turn(g.upperarm[i], Quat::rotZ(s*118*D)); turn(g.lowerarm[i], Quat::rotZ(s*24*D)); turn(g.thigh[i], Quat::rotZ(s*24*D)); }
        if (kind == kCrouch) { turn(g.thigh[i], Quat::rotZ(s*12*D)*Quat::rotX(-108*D)); turn(g.calf[i], Quat::rotX(130*D)); turn(g.foot[i], Quat::rotX(-22*D)); turn(g.upperarm[i], Quat::rotZ(s*16*D)*Quat::rotX(-60*D)); turn(g.lowerarm[i], Quat::rotX(-128*D)); }
        if (kind == kRun)    { const bool fore = i == 1; turn(g.thigh[i], Quat::rotX((fore ? -62 : 24)*D)); turn(g.calf[i], Quat::rotX((fore ? 78 : 38)*D)); turn(g.foot[i], Quat::rotX((fore ? -6 : 24)*D)); turn(g.upperarm[i], Quat::rotZ(s*8*D)*Quat::rotX((fore ? 48 : -36)*D)); turn(g.lowerarm[i], Quat::rotX(-92*D)); }
    }
    if (bends) *bends = skin::bendsNow(g, p);
    std::vector<Mat4> m; p.skinningMatrices(sk, m); m.resize(kFingerFirst+kFingerMatrices); placeFingers(m[g.hand[0]], m[g.hand[1]], nullptr, m.data());
    if (fist > 0) { const pm::HandFrame& h = pm::handFrame(woman);
        for (int s = 0; s < 2; ++s) for (int f = 0; f < pm::kFingers; ++f) { const Vec3 w = sk.bindWorldPos[g.hand[s]]; auto side = [s](Vec3 v) { if (!s) v.x = -v.x; return v; }; Mat4 at = m[g.hand[s]];
            for (int j = 0; j < 3; ++j) { const float a = fist*(f == 0 ? .35f : j == 0 ? 1.2f : j == 1 ? 1.35f : .8f); Vec3 ax = side(h.flex[f]); if (!s) ax = ax*-1.f; const Vec3 o = w + side(h.joint[f][j]); const Quat q = Quat::axisAngle(ax, a);
                Mat4 r; for (int k = 0; k < 4; ++k) for (int c = 0; c < 4; ++c) r.m[k][c] = k == c; const Vec3 X = rotate(q,Vec3(1,0,0)), Y = rotate(q,Vec3(0,1,0)), Z = rotate(q,Vec3(0,0,1)), T = o - rotate(q,o); const Vec3 R[4] = {X,Y,Z,T}; for (int k = 0; k < 4; ++k) { r.m[k][0] = R[k].x; r.m[k][1] = R[k].y; r.m[k][2] = R[k].z; }
                at = r*at; m[pm::fingerBone(woman,s,f,j)] = at; } } }
    return m;
}
inline Vec3 through(const Mat4& m, const Vec3& p) { return Vec3(p.x*m.m[0][0]+p.y*m.m[1][0]+p.z*m.m[2][0]+m.m[3][0], p.x*m.m[0][1]+p.y*m.m[1][1]+p.z*m.m[2][1]+m.m[3][1], p.x*m.m[0][2]+p.y*m.m[1][2]+p.z*m.m[2][2]+m.m[3][2]); }
inline std::vector<Vec3> worn(const skin::GameMesh& g, const std::vector<Mat4>& m, const std::vector<Vec3>* from = nullptr) {      // from: the bind pose with its corrections
    const std::vector<Vec3>& P = from ? *from : g.p; std::vector<Vec3> o(P.size(), Vec3(0,0,0)); for (size_t i = 0; i < o.size(); ++i) for (int k = 0; k < 4; ++k) if (g.w[i].w[k] > 0) o[i] = o[i] + through(m[skin::gameBone(g.w[i].b[k], g.female)], P[i])*g.w[i].w[k]; return o;
}
// The same with the stored corrections, as the game should do it.
inline std::vector<Vec3> wornWell(const skin::GameMesh& g, const skin::BendSet& s, const HumanRig& rig, int kind, float fist = 0) { skin::Bends b; const auto m = palette(rig, kind, g.female, fist, &b); auto p = g.p; skin::correct(s, b, p); return worn(g, m, &p); }
} // namespace bent
