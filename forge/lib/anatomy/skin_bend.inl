// skin_bend.inl - what plain bending by bones loses, put back. Bones alone fold a
// joint like a garden hose: the elbow and the knee get thin and the groin and the
// armpit cut in. Here each joint is bent as far as it goes, the result is compared
// with the form the skin has when open, and the difference is stored. Part of skin.h.
//
//   BendSet c = bendsOf(rig, mesh)            once, when the person is made
//   auto t = bendsNow(rig, pose)              how far each joint is bent, every frame
//   correct(c, t, points)                     added to the bind pose before the bones move it
//
// Points of level 1 and 2 are the first ones of level 0, so one store serves all three.
// The way: smooth the open skin and remember what the smoothing took away, in the frame of
// each point; bend, smooth, and give the detail back in the frame it has then.
enum BendId { bElbow, bArmUp, bArmFront, bHip, bKnee, bWrist, bHeadLeft, bHeadRight, bHeadDown, kBends };      // up to bWrist each side goes by itself
struct BendDef { const char* name; float full; float from[3], half[3]; };        // degrees at which the store is whole; the box of even points (|x|) it may move
constexpr BendDef kBend[kBends] = { {"elbow",135, {.36f,1.17f,0}, {.17f,.17f,.2f}}, {"arm up",150, {.18f,1.34f,0}, {.17f,.20f,.3f}}, {"arm to the front",90, {.18f,1.34f,0}, {.17f,.20f,.3f}},
    {"hip",110, {.10f,.92f,0}, {.20f,.20f,.3f}}, {"knee",135, {.19f,.50f,0}, {.17f,.18f,.3f}}, {"wrist",65, {.47f,.94f,0}, {.12f,.09f,.2f}},
    {"head to the left",65, {0,1.53f,0}, {.17f,.12f,.3f}}, {"head to the right",65, {0,1.53f,0}, {.17f,.12f,.3f}}, {"head down",45, {0,1.53f,0}, {.17f,.12f,.3f}} };
inline bool bendSided(int k) { return k <= bWrist; }

// Bends joint `k` of one side (0 left, 1 right) to `t` of its full angle.
inline void bendTo(const HumanRig& g, Pose& p, int k, int side, float t) {
    const Skeleton& sk = g.skel; const float a = kBend[k].full*t*kPi/180, s = side ? 1.f : -1.f; auto turn = [&](int bone, const Quat& q) { p.setWorldRot(sk, bone, q*p.worldRot[bone]); p.computeWorld(sk); };
    switch (k) { case bElbow: turn(g.lowerarm[side], Quat::rotX(-a)); break;
        case bArmUp: turn(g.clav[side], Quat::rotZ(s*a*.15f)); turn(g.upperarm[side], Quat::rotZ(s*a*.85f)); break;
        case bArmFront: turn(g.upperarm[side], Quat::rotX(-a)); break; case bHip: turn(g.thigh[side], Quat::rotX(-a)); break; case bKnee: turn(g.calf[side], Quat::rotX(a)); break;
        case bWrist: turn(g.hand[side], Quat::rotX(a)); break;
        case bHeadLeft: case bHeadRight: { const float m = k == bHeadLeft ? -1.f : 1.f; turn(g.neck, Quat::rotY(m*a*.45f)); turn(g.head, Quat::rotY(m*a*.55f)); } break;
        default: turn(g.neck, Quat::rotX(a*.5f)); turn(g.head, Quat::rotX(a*.5f)); }
}
struct Bends { float t[kBends][2] = {}; };                   // 0 straight .. 1 as far as it is stored; [0] left, [1] right, the head in [0]
// Read from any pose of the game: the turn of the child against its parent.
inline Bends bendsNow(const HumanRig& g, const Pose& p) {
    const Skeleton& sk = g.skel; Bends o; auto rel = [&](int up, int lo, const Vec3& v) { const Quat q = conjugate(p.worldRot[up])*p.worldRot[lo], r = conjugate(sk.bindWorldRot[up])*sk.bindWorldRot[lo]; return rotate(sk.bindWorldRot[up]*q*conjugate(r)*conjugate(sk.bindWorldRot[up]), v); };      // where a direction of the bind pose points now, the parent held still
    const Vec3 down(0,-1,0); auto angle = [&](const Vec3& d) { return std::acos(clampf(dot(d,down),-1,1))*180/kPi; }; auto take = [](float deg, int k) { const float x = saturate(deg/kBend[k].full); return x*x; };
    for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f;
        o.t[bElbow][i] = take(angle(rel(g.upperarm[i], g.lowerarm[i], down)), bElbow); { const Vec3 d = rel(g.thigh[i], g.calf[i], down); o.t[bKnee][i] = d.z < 0 ? take(angle(d), bKnee) : 0; }
        { const Vec3 d = rel(g.pelvis, g.thigh[i], down); o.t[bHip][i] = d.z > 0 ? take(angle(d), bHip)*saturate(d.z/std::max(.05f, std::sqrt(d.x*d.x+d.z*d.z))) : 0; }
        { const Vec3 d = rel(g.chest, g.upperarm[i], down); const float a = angle(d), h = std::max(1e-4f, std::sqrt(d.x*d.x+d.z*d.z)), out = smoothstep01(saturate(s*d.x/h)), front = saturate(d.z/h); const float up = std::max(out, smoothstep01((a-90)/60)); o.t[bArmUp][i] = take(a, bArmUp)*up; o.t[bArmFront][i] = take(a, bArmFront)*front*(1-up); }
        { const Vec3 d = rel(g.lowerarm[i], g.hand[i], down); o.t[bWrist][i] = d.z < 0 ? take(angle(d), bWrist) : 0; } }
    const Vec3 f = rel(g.chest, g.head, Vec3(0,0,1)); const float yaw = std::atan2(f.x, f.z)*180/kPi, nod = std::asin(clampf(-f.y,-1,1))*180/kPi; o.t[bHeadRight][0] = yaw > 0 ? take(yaw, bHeadRight) : 0; o.t[bHeadLeft][0] = yaw < 0 ? take(-yaw, bHeadLeft) : 0; o.t[bHeadDown][0] = nod > 0 ? take(nod, bHeadDown) : 0; return o;
}
struct BendSet { Shape s[kBends]; std::vector<uint8_t> right; double seconds = 0; size_t bytes() const { size_t n = 0; for (auto& q : s) n += q.bytes(); return n; } };      // right: 1 for points of the right half
// The three columns a point is moved by, and its place.
struct Moved { Vec3 X, Y, Z, T; Vec3 at(const Vec3& p) const { return X*p.x + Y*p.y + Z*p.z + T; } Vec3 dir(const Vec3& p) const { return X*p.x + Y*p.y + Z*p.z; }
    Vec3 undo(const Vec3& d) const { const Vec3 a = cross(Y,Z), b = cross(Z,X), c = cross(X,Y); const float D = dot(X,a); return std::fabs(D) < .05f ? Vec3(0,0,0) : Vec3(dot(a,d), dot(b,d), dot(c,d))*(1/D); } };
inline Moved movedBy(const GameMesh& g, size_t i, const std::vector<Mat4>& m) { Moved o; o.X = o.Y = o.Z = o.T = Vec3(0,0,0); for (int k = 0; k < 4; ++k) if (g.w[i].w[k] > 0) { const Mat4& q = m[gameBone(g.w[i].b[k], g.female)]; const float w = g.w[i].w[k]; o.X = o.X + Vec3(q.m[0][0],q.m[0][1],q.m[0][2])*w; o.Y = o.Y + Vec3(q.m[1][0],q.m[1][1],q.m[1][2])*w; o.Z = o.Z + Vec3(q.m[2][0],q.m[2][1],q.m[2][2])*w; o.T = o.T + Vec3(q.m[3][0],q.m[3][1],q.m[3][2])*w; } return o; }

inline double volumeAll(const GameMesh& g, const std::vector<Mat4>& m, const std::vector<Vec3>* as) { std::vector<Vec3> q; if (!as) { q.resize(g.p.size()); for (size_t i = 0; i < q.size(); ++i) q[i] = movedBy(g, i, m).at(g.p[i]); as = &q; } double v = 0; for (auto& f : g.f[0]) { const auto x = split(f); for (int e = 0; e < 6; e += 3) v += dot((*as)[x[e]], cross((*as)[x[e+1]], (*as)[x[e+2]]))/6; } return v; }
inline BendSet bendsOf(const HumanRig& rig, const GameMesh& g) {
    const double t0 = forge::now(); const Around at(g.f[0], g.p.size()); BendSet S; S.right.resize(g.p.size()); for (size_t i = 0; i < S.right.size(); ++i) S.right[i] = g.even[i].x > 0;
    forge::parallelFor(kBends, [&](int k) {
        const BendDef& D = kBend[k]; std::vector<int> zone; std::vector<float> much; std::vector<int> id(g.p.size(), -1);
        for (size_t i = 0; i < g.p.size(); ++i) { const Vec3& e = g.even[i]; const float r = length(Vec3((std::fabs(e.x)-D.from[0])/D.half[0], (e.y-D.from[1])/D.half[1], e.z/D.half[2])); if (r < 1) { id[i] = (int)zone.size(); zone.push_back((int)i); much.push_back(1-smoothstep01((r-.55f)/.45f)); } }
        const Skeleton& sk = rig.skel; Pose p; p.init(sk); p.resetToBind(sk); p.computeWorld(sk); if (bendSided(k)) for (int i = 0; i < 2; ++i) bendTo(rig, p, k, i, 1); else bendTo(rig, p, k, 0, 1);
        std::vector<Mat4> m; p.skinningMatrices(sk, m); m.resize(kFingerFirst+kFingerMatrices); placeFingers(m[rig.hand[0]], m[rig.hand[1]], nullptr, m.data());
        const size_t n = zone.size(); std::vector<Moved> M(n); std::vector<Vec3> A(n), P(n); for (size_t j = 0; j < n; ++j) { M[j] = movedBy(g, zone[j], m); A[j] = g.open[zone[j]]; P[j] = M[j].at(g.p[zone[j]]); }
        // the smoothing goes by the edges of the open skin, the same in both poses; the rim of the zone stands still
        std::vector<int> from(n+1, 0), to; for (size_t j = 0; j < n; ++j) { for (int x : at.next[zone[j]]) if (id[x] >= 0) to.push_back(id[x]); from[j+1] = (int)to.size(); }
        const int turns = k == bArmUp || k == bArmFront ? 220 : k == bHip ? 130 : 60;
        auto smooth = [&](std::vector<Vec3> q) { std::vector<Vec3> o(n); for (int t = 0; t < turns; ++t) { for (size_t j = 0; j < n; ++j) { const int a = from[j], b = from[j+1]; if (b-a < (int)at.next[zone[j]].size() || b == a) { o[j] = q[j]; continue; } Vec3 c(0,0,0); for (int e = a; e < b; ++e) c = c+q[to[e]]; o[j] = lerp(q[j], c*(1.f/(b-a)), .6f); } q.swap(o); } return q; };
        const auto As = smooth(A), Ps = smooth(P); auto frame = [&](const std::vector<Vec3>& q, size_t j, Vec3* F) { Vec3 N(0,0,0); const int a = from[j], b = from[j+1]; for (int f : at.face[zone[j]]) { const Face4& c = g.f[0][f]; if (id[c[0]] < 0 || id[c[1]] < 0 || id[c[2]] < 0 || id[c[3]] < 0) return false; N = N + cross(q[id[c[2]]]-q[id[c[0]]], q[id[c[3]]]-q[id[c[1]]]); } if (b == a) return false; F[0] = normalizeSafe(N, Vec3(0,1,0)); const Vec3 t = q[to[a]]-q[j]; F[1] = normalizeSafe(t - F[0]*dot(t,F[0]), Vec3(1,0,0)); F[2] = cross(F[0],F[1]); return true; };
        std::vector<Vec3> c(n, Vec3(0,0,0)); for (size_t j = 0; j < n; ++j) { Vec3 F[3], Q[3]; if (!frame(As,j,F) || !frame(Ps,j,Q)) continue; const Vec3 d = A[j]-As[j]; Vec3 u = Ps[j] + Q[0]*dot(d,F[0]) + Q[1]*dot(d,F[1]) + Q[2]*dot(d,F[2]) - P[j]; const float l = length(u); if (l > .050f) u = u*(.050f/l); c[j] = u*much[j]; }
        // Smoothing makes what is round smaller, the buttock and the knee most. The flesh a joint had when open it keeps: what the
        // bones and the smoothing took is given back along the skin, there most where the smoothing took it.
        { std::vector<int> all; for (size_t f = 0; f < g.f[0].size(); ++f) { const Face4& q = g.f[0][f]; if (id[q[0]] >= 0 && id[q[1]] >= 0 && id[q[2]] >= 0 && id[q[3]] >= 0) all.push_back((int)f); }
            // volume between the patch and one fixed point, open and bent; the rim is moved by the bones alone in both, so only the part a push can change counts
            auto cone = [&](const std::vector<Vec3>& q, const Vec3& o) { double v = 0; for (int f : all) { const auto x = split(g.f[0][f]); for (int e = 0; e < 6; e += 3) v += dot(q[id[x[e]]]-o, cross(q[id[x[e+1]]]-o, q[id[x[e+2]]]-o))/6; } return v; };
            std::vector<Vec3> now(n), up(n, Vec3(0,0,0)); for (size_t j = 0; j < n; ++j) now[j] = P[j]+c[j]; for (int f : all) { const Face4& q = g.f[0][f]; const Vec3 a = cross(P[id[q[2]]]-P[id[q[0]]], P[id[q[3]]]-P[id[q[1]]])*.125f; for (int v : q) up[id[v]] = up[id[v]] + a; }
            const double lost = volumeAll(g, m, nullptr) - cone(P, Vec3(0,1,0)) + cone(now, Vec3(0,1,0)); const double want = .995*volumeAll(g, {}, &g.open); double can = 0; std::vector<float> w(n); for (size_t j = 0; j < n; ++j) { const float A = length(up[j]); w[j] = A > 1e-12f ? much[j]*(.0015f + std::max(0.f, -dot(c[j], up[j]*(1/A)))) : 0; can += w[j]*A; }
            const float push = can > 1e-9 ? (float)clampf((float)((want-lost)/can), 0.f, 4.f) : 0; for (size_t j = 0; j < n; ++j) { const float A = length(up[j]); if (A > 1e-12f) c[j] = c[j] + up[j]*(1/A)*std::min(.022f, push*w[j]); } }
        // one smooth push, not a new texture
        for (int t = 0; t < 12; ++t) { std::vector<Vec3> o = c; for (size_t j = 0; j < n; ++j) { const int a = from[j], b = from[j+1]; if (b == a) continue; Vec3 s(0,0,0); for (int e = a; e < b; ++e) s = s+c[to[e]]; o[j] = lerp(c[j], s*(1.f/(b-a)), .5f); } c.swap(o); }
        std::vector<Vec3> full(g.p.size(), Vec3(0,0,0)), none(g.p.size(), Vec3(0,0,0)); for (size_t j = 0; j < n; ++j) { Vec3 u = M[j].undo(c[j]); const float l = length(u); if (l > .060f) u = u*(.060f/l); if (std::fabs(g.p[zone[j]].x) < 1e-5f && k != bHeadLeft && k != bHeadRight) u.x = 0; full[zone[j]] = u; } S.s[k] = Shape(full, none, 1.5e-4f); });
    S.seconds = forge::now()-t0; return S;
}
// Moves the first p.size() points: a whole level.
inline void correct(const BendSet& S, const Bends& b, std::vector<Vec3>& p) { for (int k = 0; k < kBends; ++k) { const float l = b.t[k][0], r = bendSided(k) ? b.t[k][1] : l; if (l > .002f || r > .002f) S.s[k].add(p, [&](size_t i) { return S.right[i] ? r : l; }); } }

// The face in motion (face_pose.inl): where every point of a level goes for an expression. Which lip a point
// behind the slit belongs to is known from the net (GameMesh::lip), not from its place.
inline std::vector<Vec3> faced(const face::Mover& M, const GameMesh& g, const face::Pose& e, int level = 0) {
    std::vector<Vec3> p(g.p.begin(), g.p.begin()+g.count[level]); const std::vector<Vec3>& n = level ? g.coarse[level-1].n : g.n; if (level) p = g.coarse[level-1].p;
    forge::parallelFor((int)p.size(), [&](int i) { if (g.even[i].y < 1.45f) return; const float l = g.lip[i]; const Vec3 u = std::fabs(l) > .02f ? Vec3(0, l > 0 ? -1.f : 1.f, 0) : n[i]; p[i] = M.posed(p[i], e, face::Mover::Skin, &u); });
    if (e.shut[0] > 0 || e.shut[1] > 0 || e.squint != 0 || e.pitch != 0) {      // the lid draws the skin round it along, softly up to the brow and down to the cheek, not in one row of the mesh
        const std::vector<Vec3>& a = level ? g.coarse[level-1].p : g.p; const Around at(g.f[level], a.size()); const auto& E = M.f->eye; auto offLid = [&](const Vec3& q) { const float t = saturate((q.x-E.en.x)/(E.ex.x-E.en.x)); auto on = [&](const face::Line& l) { const float x = t*(l.size()-1); const int k = std::min((int)x, (int)l.size()-2); return lerpf(l[k].y, l[k+1].y, x-k); }; return std::max(q.y-on(E.upper), on(E.lower)-q.y); }; std::vector<Vec3> d(a.size(), Vec3(0,0,0)), was; std::vector<int> hit;
        for (size_t i = 0; i < a.size(); ++i) { const float s = a[i].x < 0 ? -1.f : 1.f; const Vec3 q(std::fabs(a[i].x), a[i].y, a[i].z); if (q.z < E.c.z || sq(q.x-E.c.x)+sq(q.y-E.c.y) > sq(.027f)) continue; const Vec3 r = M.lids(q, e, s)-q; d[i] = Vec3(r.x*s, r.y, r.z); const float h = E.ball(q); if (h < -.0004f) { p[i] = a[i]; d[i] = Vec3(0,0,0); continue; }      // the lining behind the lids lies inside the eyeball and rests there
            if (h > .0042f || (h > .0005f && offLid(q) > .0028f)) hit.push_back((int)i); }
        was = d; std::vector<Vec3> o(hit.size()); for (int t = 0; t < (level ? 60 >> (2*level) : 60); ++t) { for (size_t j = 0; j < hit.size(); ++j) { Vec3 c(0,0,0); const auto& nx = at.next[hit[j]]; for (int k : nx) c = c+d[k]; o[j] = lerp(d[hit[j]], c*(1.f/nx.size()), .7f); } for (size_t j = 0; j < o.size(); ++j) d[hit[j]] = o[j]; }
        for (int i : hit) { p[i] = p[i] + d[i]-was[i]; Vec3 q(std::fabs(p[i].x), p[i].y, p[i].z); const float h = E.ball(q), least = std::min(.0012f, E.ball(Vec3(std::fabs(a[i].x),a[i].y,a[i].z))); if (h < least) { const Vec3 u = normalizeSafe(q-E.c, Vec3(0,0,1))*(least-h); p[i] = p[i] + Vec3(p[i].x < 0 ? -u.x : u.x, u.y, u.z); } } }      // never into the eyeball
    return p;
}
