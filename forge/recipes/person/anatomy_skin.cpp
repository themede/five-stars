// anatomy_skin.cpp - the finished person as the game wears them: one mesh with
// three levels, two atlases (body, head), weights on the rig and the fingers.
//   forge look anatomy_skin
//   ... --set map=1..4 [--set dark=1]      the new skin maps on the head: ours, scan, photo, mix (docs/anatomy/maps.md)
//   ... --set female=1 --set muscle=0..200 --set fat=0..200 --set figure=1..7 --set seed=1.. --set age=18..90
// What it is made of and what to do next: docs/anatomy/skin.md.
#include "../../lib/anatomy/person.h"
#include "../../lib/anatomy/maps.h"
namespace anat {
#include "../../lib/anatomy/skin_pose.inl"
}
using namespace anat;
static Body B; static std::unique_ptr<skin::Flesh> F; static skin::GameMesh W; static std::array<skin::Unwrap,3> U;

// A plain skin, only so that the shape can be judged: the textures come later.
static std::unique_ptr<maps::Skin> Maps; static bool GAME = false;
// How much of a place below the neck is palm, knuckle, nail, ...: by the chart it lies on, its normal and the marks.
static maps::Limb limbAt(const Vec3& w, const Vec3& n0, int c) {
    maps::Limb l; const Vec3 p(std::fabs(w.x), w.y, w.z), n(w.x < 0 ? -n0.x : n0.x, n0.y, n0.z); const bool f = B.who.female; const auto near_ = [&](const Vec3& q, float r) { return std::exp(-lengthSq(p-q)/(r*r)); }; using maps::step01;
    const Vec3 pat = B.at("patella"), ole = B.at("olecranon"), wr = B.at("j_wrist"); const bool arm = p.x > .13f && p.y < 1.36f && p.y > .70f;
    l.joint = std::max(.8f*near_(pat, .034f)*step01(0, .5f, n.z), .9f*near_(ole, .026f)*step01(.1f, .6f, -n.z));
    if (F) { const float R = f ? .0165f : .0125f; l.areola = 1 - step01(R*.78f, R*1.15f, length(p - F->bust)*(1 + .10f*noise(p*260.f))); }
    if (arm) l.sun = .9f*step01(1.27f, 1.12f, p.y); if (p.y > 1.43f) l.sun = .7f*step01(1.43f, 1.52f, p.y);
    if (arm && p.y < wr.y + .03f) {
        const pm::HandFrame& hf = pm::handFrame(f); int best = 0; float bd = 1; for (int k = 0; k < pm::kFingers; ++k) for (int j = 0; j < 4; ++j) { const float d = length(p - wr - hf.joint[k][j]); if (d < bd) { bd = d; best = k; } }
        const Vec3 pulp = normalizeSafe(hf.pulp[best], Vec3(-1,0,0)), thenar = normalizeSafe(hf.pulp[2], Vec3(-1,0,0)); const bool digit = c >= skin::cFinger && c < skin::cToe; const float facing = dot(n, digit ? pulp : thenar);
        l.palm = (digit ? step01(-.10f, .45f, facing) : c == skin::cPalm || c == skin::cPalmL ? 1.f : step01(.35f, .75f, facing))*step01(wr.y + .012f, wr.y - .014f, p.y); l.tip = near_(wr + hf.joint[best][3], .011f);
        const float back = step01(.10f, .55f, -facing); for (int j = 0; j < 3; ++j) { const Vec3 q = wr + hf.joint[best][j]; if (best == pm::kThumb && j == 0) continue; const float g = near_(q, j ? .0075f : .010f)*back; l.joint = std::max(l.joint, .75f*g); if (g > l.wrinkle) { l.wrinkle = g; l.along = dot(p - q, normalizeSafe(hf.joint[best][std::min(j+1,3)] - hf.joint[best][j], Vec3(0,-1,0))); } }
        if (F) for (const auto& q : F->nail) if (!q.empty() && lengthSq(p-q[0]) < 2.5e-4f) l.nail = std::max(l.nail, skin::Flesh::onNail(q, p)); l.palm *= 1 - l.nail; }
    if (p.y < .13f && !arm) { l.palm = std::max(l.palm, step01(.022f, .010f, p.y)*step01(.25f, -.35f, n.y)); l.joint = std::max(l.joint, .5f*near_(Vec3(p.x, .040f, -.058f), .022f)); l.tip = std::max(l.tip, .5f*step01(.150f, .175f, p.z)); }
    l.fold = .7f*near_(Vec3(.145f, 1.335f, -.005f), .030f) + .6f*near_(Vec3(.028f, .850f, .010f), .040f); return l;
}
static void paintSkin(const S& s, M& m, int chart) {
    if (Maps) {
        const float fine = std::max(.00013f, s.fw*.8f); maps::Limb l; const bool low = !skin::headChart(chart); if (low) l = limbAt(s.P, s.N, chart); maps::Sample k; Maps->at(s.P, s.N, fine, k, low ? &l : nullptr); auto g = [](float v) { return std::pow(saturate(v), 1/2.2f); }; m.c = Vec3(g(k.colour.x), g(k.colour.y), g(k.colour.z)); m.r = k.rough; m.h = Maps->relief(s.P, Maps->place(s.P), fine) + (low ? l.relief(s.P, fine) : 0); m.ao = 1 - .3f*k.cavity; return; }
    const bool f = B.who.female; const Vec3 p(std::fabs(s.P.x), s.P.y, s.P.z); const auto near_ = [&](const Vec3& c, float r) { return std::exp(-lengthSq(p-c)/(r*r)); };
    Vec3 c = f ? Vec3(.80f,.61f,.52f) : Vec3(.74f,.55f,.45f); float r = .56f; c = c*(1 + .035f*noise(s.P*38.f) + .025f*noise(s.P*170.f));
    const float red = .55f*near_(B.at("patella"),.035f) + .5f*near_(B.at("olecranon"),.030f) + .4f*near_(Vec3(.040f,1.640f,.080f),.024f) + .5f*near_(Vec3(0,1.650f,.112f),.016f) + .35f*smoothstep01((.885f-p.y)/.05f)*smoothstep01((p.x-.13f)/.02f) + .35f*smoothstep01((.035f-p.y)/.03f);
    c = lerp(c, c*Vec3(1.02f,.80f,.76f).x, 0); c = Vec3(c.x*(1+.02f*red), c.y*(1-.16f*red), c.z*(1-.18f*red));
    if (F) { const float d = length(p-F->bust), R = f ? .0165f : .0125f; const float a = 1-smoothstep01((d-R*.8f)/(R*.45f)); c = lerp(c, f ? Vec3(.60f,.36f,.31f) : Vec3(.52f,.33f,.27f), a*.8f);
        for (const auto& n : F->nail) if (!n.empty() && lengthSq(p-n[0]) < 2.5e-4f) { const float k = skin::Flesh::onNail(n, p); c = lerp(c, Vec3(.86f,.68f,.62f), k*.8f); r = lerpf(r, .28f, k); } }
    if (p.y > 1.59f && p.y < 1.64f && p.z > .070f && p.x < .028f) for (const Part& q : B.parts) if (q.name == "upper_lip" || q.name == "lower_lip") { const float k = 1-smoothstep01((q.f(s.P)-.0003f)/.0016f); c = lerp(c, f ? Vec3(.66f,.35f,.33f) : Vec3(.60f,.37f,.33f), k*.85f); r = lerpf(r,.40f,k); }
    m.c = c; m.r = r;
}
// What the game's shader (common.hlsli, moveFace) wants to know of a point of the face: round the eyes the way to
// the shut lid in millimetres, round the mouth the share of the jaw, the pull of the lips and how far inside it lies.
// `lip`: 1 on the upper lip and what lies behind it, -1 on the lower, as the mesh was laid. Where the lips touch, the place
// alone cannot tell them apart: neighbours went up and down in turn and the open mouth had ragged edges.
static Vec3 motionOf(const Vec3& p, float lip) {
    face::Move m = face::moveOf(B, p); const float sure = smoothstep01((std::fabs(lip) - .05f)/.20f); m.jaw = lerpf(m.jaw, lip > 0 ? 0.f : 1.f, sure); if (sure > 0) m.lip = lerpf(m.lip, lip > 0 ? std::fabs(m.lip) : -std::fabs(m.lip), sure); const Vec3 eye = B.at("eye"), st = B.at("stomion"); const float y = (p.y - eye.y)/(eye.y - st.y)*62.f;
    return y > -25 ? m.toShut*1000.f : Vec3(m.jaw, m.lip, m.inside);
}
// Teeth, gums and tongue: whole pieces that go with the skull or the jaw.
static void addMouth() {
    for (const Part& q : B.parts) { const bool up = q.name == "teeth_upper" || q.name == "gum_upper", low = q.name == "teeth_lower" || q.name == "gum_lower" || q.name == "tongue"; if (!up && !low) continue; const bool tooth = q.name[1] == 'e'; const bool tongue = q.name == "tongue";
        TriMesh t; surfaceNets(q.f, q.lo, q.hi, tooth ? .0008f : .0013f, t); if (t.v.empty()) continue; const size_t first = PCS.size();
        With k; G.atlas = 1; G.group = 64; G.shade = W.female ? kShadeHeadWoman : kShadeHeadMan; G.w = rigid(B.rig.head); G.dens = .45f;
        G.paint = [tooth,tongue](const S& s, M& m) { const float n = noise(s.P*700.f); m.c = tooth ? Vec3(.80f,.76f,.67f)*(1 + .03f*n) : tongue ? Vec3(.62f,.34f,.33f)*(1 + .10f*n) : Vec3(.66f,.37f,.36f)*(1 + .06f*n); m.r = tooth ? .22f : .34f; };
        ChartOptions co; co.lodErr[1] = .0005f; co.lodErr[2] = .0025f; addTriMesh(t, co); for (size_t i = first; i < PCS.size(); ++i) for (Vtx& v : PCS[i].v) v.motion = Vec3(up ? 0.f : 1.f, 0, 1); }
}
static void addSkin() {
    const auto& u = U[LOD]; const auto ix = W.tris(LOD); std::vector<Piece> P(skin::kCharts); std::vector<int> at(u.vert.size()); std::vector<std::vector<float>> lips(skin::kCharts);
    for (size_t i = 0; i < u.vert.size(); ++i) { Piece& q = P[u.chart[i]]; at[i] = (int)q.v.size(); Vtx v; const int k = u.vert[i]; v.p = W.bind(LOD)[k]; v.n = W.bindN(LOD)[k]; v.a = u.uv[i].first; v.b = u.uv[i].second; for (int j = 0; j < 4; ++j) { v.w.w[j] = W.w[k].w[j]; v.w.b[j] = skin::gameBone(W.w[k].b[j], W.female); } q.v.push_back(v); lips[u.chart[i]].push_back(W.lip[k]); }
    for (size_t i = 0; i < u.uv.size(); ++i) { Piece& q = P[u.chart[i]]; q.W = q.v.size() && q.W == 1 && q.H == 1 ? 1e-4f : q.W; }
    for (Piece& q : P) { q.W = q.H = 1e-4f; } for (size_t i = 0; i < U[0].uv.size(); ++i) { Piece& q = P[U[0].chart[i]]; q.W = std::max(q.W, U[0].uv[i].first); q.H = std::max(q.H, U[0].uv[i].second); }
    for (size_t i = 0; i < ix.size(); ++i) { const size_t face = i/6; const auto& c = u.corner[face]; const auto& f = W.f[LOD][face]; for (int k = 0; k < 4; ++k) if ((uint32_t)f[k] == ix[i]) { P[W.chart[LOD][face]].ix.push_back((uint32_t)at[c[k]]); break; } }
    for (int c = 0; c < skin::kCharts; ++c) { if (P[c].ix.empty()) continue; for (Vtx& v : P[c].v) { v.u = v.a/P[c].W; v.v = v.b/P[c].H; }
        With k; G.atlas = skin::headChart(c); G.shade = kShadeSkin; G.w = nullptr; const bool pocket = c == skin::cEye || c == skin::cEyeL || c == skin::cMouth || c == skin::cNostril || c == skin::cNostrilL; G.dens = pocket ? .5f : 1.f;
        if (pocket) G.paint = [](const S&, M& m) { m.c = Vec3(.36f,.14f,.13f); m.r = .45f; }; else G.paint = [c](const S& s, M& m) { paintSkin(s, m, c); };
        if (GAME) { G.shade = skin::headChart(c) ? (W.female ? kShadeHeadWoman : kShadeHeadMan) : kShadeBody; const bool armChart = c == skin::cArm || c == skin::cArmL || (c >= skin::cHandBack && c <= skin::cPalmL) || (c >= skin::cFinger && c < skin::cToe);
            G.group = skin::headChart(c) ? 2 : armChart ? 4 : 1;      // the shade is baked in the bind pose: an arm at the side and the head on the neck must not leave theirs behind
            if (skin::headChart(c)) for (size_t i = 0; i < P[c].v.size(); ++i) P[c].v[i].motion = motionOf(P[c].v[i].p, lips[c][i]); }
        finalizePiece(P[c]); }
}
// The ball looks straight ahead; the shader turns and paints it, and works out the shape of the cornea there.
static void writeStand(const char* path);
static constexpr float kBall = 12.f;
static void addBalls() {
    for (int i = 0; i < 2; ++i) { Vec3 e = B.at("eye"); if (!i) e.x = -e.x; e = uneven(B, e);
        With k; G.atlas = 1; G.group = 64; G.dens = .25f; G.shade = W.female ? kShadeEyeWoman : kShadeEyeMan; G.w = rigid(B.rig.head); G.paint = [](const S&, M& m) { m.c = Vec3(.78f,.74f,.72f); m.r = .1f; };
        addGrid(40, 26, .03f, .02f, true, [=](float u, float v) { const float th = 2.0f*(v < .45f ? v*1.2f : .54f + (v-.45f)*.8364f), a = 2*kPi*u; const Vec3 d(std::sin(th)*std::cos(a), std::sin(th)*std::sin(a), std::cos(th)); return e + d*((kBall + 1.04f*saturate(1 - 2*(1 - d.z)/.24f))*.001f); }, nullptr);
        for (Vtx& v : PCS.back().v) { v.n = normalizeSafe(v.p - e, Vec3(0,0,1)); v.motion = Vec3(0,0,0); } windByNormals(PCS.back()); 
        // the pink corner by the nose
        const face::Eye& y = face::formOf(B)->eye; Vec3 c = y.caruncle(); if (!i) c.x = -c.x; G.shade = W.female ? kShadeHeadWoman : kShadeHeadMan; G.dens = .6f; G.paint = [](const S& s, M& m) { m.c = Vec3(.70f,.44f,.40f)*(1 + .10f*noise(s.P*1500.f)); m.r = .24f; };
        addGrid(18, 10, .010f, .005f, true, [=](float u, float v) { const float a = 2*kPi*u, q = kPi*(v-.5f); return c + Vec3(std::cos(q)*std::cos(a)*.0039f, std::sin(q)*.0018f, std::cos(q)*std::sin(a)*.0021f); }, nullptr);
        for (Vtx& v : PCS.back().v) { v.n = normalizeSafe(v.p - c, Vec3(0,0,1)); v.motion = Vec3(0,0,0); } windByNormals(PCS.back()); }
    if (LOD == 0) { writeStand("stand.bin"); const face::Eye& y = face::formOf(B)->eye; const Vec3 e = B.at("eye"), s = B.at("stomion"), a = B.at("alare"), t = B.at("tragion"), c = B.at("cheilion"), n = B.at("pronasale"); FILE* o = nullptr; fopen_s(&o, "face.txt", "w"); auto put = [&](const char* k, const Vec3& v) { fprintf(o, "%s %.2f %.2f %.2f\n", k, v.x*1000, v.y*1000, v.z*1000); }; put("eye", e); put("stomion", s); put("cheilion", c); put("alare", a); put("tragion", t); put("nose", n); put("chin", B.at("chin_front")); put("glabella", B.at("glabella"));
        for (size_t i = 0; i < y.upper.size(); i += 4) fprintf(o, "lid %.2f %.2f %.2f\n", (y.upper[i].x-e.x)*1000, (y.upper[i].y-e.y)*1000, (y.lower[i].y-e.y)*1000); fclose(o); }
}
static void addEyes() {
    for (int i = 0; i < 2; ++i) { Vec3 e = B.at("eye"); if (!i) e.x = -e.x; e = uneven(B, e); const float r = .0120f; TriMesh t; surfaceNets([e,r](const Vec3& p) { return length(p-e)-r; }, e-Vec3(.014f,.014f,.014f), e+Vec3(.014f,.014f,.014f), .0011f, t);
        With k; G.atlas = 1; G.shade = kShadeEye; G.w = rigid(B.rig.head); G.dens = 1.5f; G.paint = [e](const S& s, M& m) { const Vec3 d = normalize(s.P-e); const float a = std::acos(clampf(d.z,-1,1))*12.f; m.c = a < 2.0f ? Vec3(.03f,.03f,.03f) : a < 5.8f ? Vec3(.30f,.22f,.13f)*(1+.3f*noise(Vec3(std::atan2(d.y,d.x)*9,a,0))) : Vec3(.86f,.84f,.81f); m.r = .12f; }; ChartOptions co; co.lodErr[1] = .0003f; co.lodErr[2] = .0015f; addTriMesh(t, co); }
}
// stand.bin: the body as the clothes are cut on it (wardrobe/wstand.h) - the distance to the skin in the open pose,
// the right hand by itself and finer, and the points of the mesh with their weights.
static void writeStand(const char* path) {
    FILE* o = nullptr; if (fopen_s(&o, path, "wb") || !o) return; const uint32_t magic = 0x44545342u; fwrite(&magic, 4, 1, o);
    const float joints[4] = { F->open.S.x, F->open.S.y, F->open.H.x, F->open.H.y }, turns[2] = { skin::kArmOut, skin::kLegOut }; fwrite(joints, 4, 4, o); fwrite(turns, 4, 2, o);
    auto grid = [&](const std::function<float(const Vec3&)>& f, Vec3 lo, Vec3 hi, float h) { int n[3] = { (int)((hi.x-lo.x)/h)+2, (int)((hi.y-lo.y)/h)+2, (int)((hi.z-lo.z)/h)+2 }; std::vector<int16_t> d((size_t)n[0]*n[1]*n[2]);
        forge::parallelFor(n[2], [&](int z) { for (int y = 0; y < n[1]; ++y) for (int x = 0; x < n[0]; ++x) d[((size_t)z*n[1]+y)*n[0]+x] = (int16_t)clampf(f(Vec3(lo.x+x*h, lo.y+y*h, lo.z+z*h))*1e5f, -32000, 32000); });
        fwrite(&lo.x, 4, 3, o); fwrite(&h, 4, 1, o); fwrite(n, 4, 3, o); fwrite(d.data(), 2, d.size(), o); };
    grid([](const Vec3& p) { return (*F)(p); }, Vec3(-.012f,-.04f,-.27f), Vec3(.78f,1.96f,.31f), .004f);
    grid([](const Vec3& p) { return (*F)(F->open.armOut(p)); }, Vec3(.115f,.735f,-.075f), Vec3(.265f,1.00f,.110f), .0016f);
    std::vector<uint8_t> on(W.p.size(), 0); for (size_t i = 0; i < W.f[0].size(); ++i) { const int c = W.chart[0][i]; if (!skin::headChart(c) || c == skin::cHead) for (int k : W.f[0][i]) on[k] = 1; }
    uint32_t n = 0; for (size_t i = 0; i < on.size(); ++i) n += on[i] && W.open[i].x > -1e-5f; fwrite(&n, 4, 1, o);
    for (size_t i = 0; i < on.size(); ++i) if (on[i] && W.open[i].x > -1e-5f) { fwrite(&W.open[i].x, 4, 3, o); for (int k = 0; k < 4; ++k) { const int b = skin::gameBone(W.w[i].b[k], W.female); fwrite(&b, 4, 1, o); } fwrite(W.w[i].w, 4, 4, o); }
    fclose(o);
}
static Recipe anatomy_skin() {
    Recipe r; r.name = "anatomy_skin";
    r.setup = [] {
        const int seed = iparam("seed", 0, 0, 9999, "номер человека, 0 обычный"); Who w = personWho((uint32_t)seed, iparam("female", 0, 0, 1, "0 мужчина, 1 женщина") != 0);
        const int fig = iparam("figure", 0, 0, (int)Figure::Count - 1, "0 как есть, 1 худой, 2 бегун, 3 атлет, 4 бодибилдер, 5 силач, 6 полный, 7 очень полный"); if (fig) w.shape = figureShape((Figure)fig);
        const int mu = iparam("muscle", -1, -1, 200, "мышцы, %, -1 как есть"), fa = iparam("fat", -1, -1, 200, "жир, %, -1 как есть"), age = iparam("age", 0, 0, 90, "возраст, 0 как есть"), tense = iparam("tense", 0, 0, 100, "напряжение мышц, %");
        if (mu >= 0) w.shape.setMuscle(mu*.01f); if (fa >= 0) w.shape.fat = fa*.01f; if (age) w.age = (float)std::max(18, age); for (float& q : w.tense) q = tense*.01f;
        const int map = iparam("map", 0, 0, 4, "карты кожи головы: 0 нет, 1 наши, 2 скан, 3 фото, 4 смесь"), dark = iparam("dark", 0, 0, 1, "тёмная кожа");
        GAME = iparam("game", 0, 0, 1, "1: как в игре, с движением лица, глазами и зубами") != 0;
        iparam("real", 1, 0, 1, "осталось от старых команд, ничего не меняет");
        B = person(w); Maps.reset(); if (map) { Maps.reset(new maps::Skin(B, maps::Tone::of(w.female, dark != 0), (maps::Way)(map-1))); if (!Maps->ok) { printf("[anatomy_skin] the skin maps found no pictures\n"); exit(1); } } F.reset(new skin::Flesh(B)); W = skin::wear(*F); if (seed) skin::bend(W, [](const Vec3& p) { return uneven(B, p); }); U = skin::unwrapOf(W); if (U[0].uv.empty()) { printf("[anatomy_skin] the unwrap does not fit the cage: forge_test_anatomy_skin -bake\n"); std::exit(1); }
        printf("[anatomy_skin] fat and skin %.1f s, mesh %.1f s, %zu/%zu/%zu triangles, %d rays lost, %d turned over\n", F->seconds, W.seconds, W.f[0].size()*2, W.f[1].size()*2, W.f[2].size()*2, W.missed, W.tangled);
    };
    r.build = [] { addSkin(); if (GAME) { addBalls(); addMouth(); } else addEyes(); };
    r.ao.sees = [](int g) { return GAME ? (g == 64 ? 64 : g) : 1; }; r.ao.radius = [](const Piece&) { return .05f; };
    r.atlases = { {4096, 2048, "tex_anatomy_skin", "body"}, {4096, 2048, "tex_anatomy_skin_head", "head"} }; r.meshFile = "anatomy_skin.mesh"; r.partNames = { "body", "head" };
    r.view.title = "anatomy_skin"; r.view.poses = bent::kPoses; r.view.pose = [](int k, ViewPose& vp) { vp.bones = bent::palette(B.rig, k, B.who.female, k == bent::kSit || k == bent::kCrouch ? .6f : 0); };
    using namespace bent;
    r.view.shots = { {"o0_front",kOpened,0.f,.02f,4.4f,.92f,28}, {"o1_side",kOpened,1.5707f,.02f,4.4f,.92f,28}, {"o2_back",kOpened,3.1416f,.02f,4.4f,.92f,28}, {"b0_bind",kBind,-.5f,.03f,4.4f,.92f,28},
                     {"p0_sit",kSit,-.9f,.10f,3.9f,.85f,28}, {"p1_reach",kReach,-.3f,.04f,4.9f,1.10f,30}, {"p2_crouch",kCrouch,-1.0f,.10f,3.9f,.85f,28}, {"h0_face",kOpened,-.35f,.02f,1.0f,1.66f,22} };
    return r;
}
FORGE_MAIN(anatomy_skin)
