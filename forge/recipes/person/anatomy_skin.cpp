// anatomy_skin.cpp - the finished person as the game wears them: one mesh with
// three levels, two atlases (body, head), weights on the rig and the fingers.
//   forge look anatomy_skin                 the stand-in bones and muscles under the skin
//   ... --set real=1                        the regions of forge/lib/anatomy/person.h
//   ... --set map=1..4 [--set dark=1]      the new skin maps on the head: ours, scan, photo, mix (docs/anatomy/maps.md)
//   ... --set female=1 --set muscle=0..200 --set fat=0..200 --set figure=1..7 --set seed=1.. --set age=18..90
// What it is made of and what to do next: docs/anatomy/skin.md.
#include "../../lib/anatomy/person.h"
#include "../../lib/anatomy/maps.h"
namespace anat {
#include "../../lib/anatomy/skin_standin.inl"
#include "../../lib/anatomy/skin_pose.inl"
}
using namespace anat;
static Body B; static std::unique_ptr<skin::Flesh> F; static skin::GameMesh W; static std::array<skin::Unwrap,3> U;

// A plain skin, only so that the shape can be judged: the textures come later.
static std::unique_ptr<maps::Skin> Maps;
static void paintSkin(const S& s, M& m) {
    if (Maps && s.P.y > 1.50f) {
        maps::Sample k; Maps->at(s.P, s.N, .00013f, k); auto g = [](float v) { return std::pow(saturate(v), 1/2.2f); }; m.c = Vec3(g(k.colour.x), g(k.colour.y), g(k.colour.z)); m.r = k.rough; m.h = Maps->relief(s.P, Maps->place(s.P), .00013f); m.ao = 1 - .3f*k.cavity; return; }
    const bool f = B.who.female; const Vec3 p(std::fabs(s.P.x), s.P.y, s.P.z); const auto near_ = [&](const Vec3& c, float r) { return std::exp(-lengthSq(p-c)/(r*r)); };
    Vec3 c = f ? Vec3(.80f,.61f,.52f) : Vec3(.74f,.55f,.45f); float r = .56f; c = c*(1 + .035f*noise(s.P*38.f) + .025f*noise(s.P*170.f));
    const float red = .55f*near_(B.at("patella"),.035f) + .5f*near_(B.at("olecranon"),.030f) + .4f*near_(Vec3(.040f,1.640f,.080f),.024f) + .5f*near_(Vec3(0,1.650f,.112f),.016f) + .35f*smoothstep01((.885f-p.y)/.05f)*smoothstep01((p.x-.13f)/.02f) + .35f*smoothstep01((.035f-p.y)/.03f);
    c = lerp(c, c*Vec3(1.02f,.80f,.76f).x, 0); c = Vec3(c.x*(1+.02f*red), c.y*(1-.16f*red), c.z*(1-.18f*red));
    if (F) { const float d = length(p-F->bust), R = f ? .0165f : .0125f; const float a = 1-smoothstep01((d-R*.8f)/(R*.45f)); c = lerp(c, f ? Vec3(.60f,.36f,.31f) : Vec3(.52f,.33f,.27f), a*.8f);
        for (const auto& n : F->nail) if (!n.empty() && lengthSq(p-n[0]) < 2.5e-4f) { const float k = skin::Flesh::onNail(n, p); c = lerp(c, Vec3(.86f,.68f,.62f), k*.8f); r = lerpf(r, .28f, k); } }
    if (p.y > 1.59f && p.y < 1.64f && p.z > .070f && p.x < .028f) for (const Part& q : B.parts) if (q.name == "upper_lip" || q.name == "lower_lip") { const float k = 1-smoothstep01((q.f(s.P)-.0003f)/.0016f); c = lerp(c, f ? Vec3(.66f,.35f,.33f) : Vec3(.60f,.37f,.33f), k*.85f); r = lerpf(r,.40f,k); }
    m.c = c; m.r = r;
}
static void addSkin() {
    const auto& u = U[LOD]; const auto ix = W.tris(LOD); std::vector<Piece> P(skin::kCharts); std::vector<int> at(u.vert.size());
    for (size_t i = 0; i < u.vert.size(); ++i) { Piece& q = P[u.chart[i]]; at[i] = (int)q.v.size(); Vtx v; const int k = u.vert[i]; v.p = W.bind(LOD)[k]; v.n = W.bindN(LOD)[k]; v.a = u.uv[i].first; v.b = u.uv[i].second; for (int j = 0; j < 4; ++j) { v.w.w[j] = W.w[k].w[j]; v.w.b[j] = skin::gameBone(W.w[k].b[j], W.female); } q.v.push_back(v); }
    for (size_t i = 0; i < u.uv.size(); ++i) { Piece& q = P[u.chart[i]]; q.W = q.v.size() && q.W == 1 && q.H == 1 ? 1e-4f : q.W; }
    for (Piece& q : P) { q.W = q.H = 1e-4f; } for (size_t i = 0; i < U[0].uv.size(); ++i) { Piece& q = P[U[0].chart[i]]; q.W = std::max(q.W, U[0].uv[i].first); q.H = std::max(q.H, U[0].uv[i].second); }
    for (size_t i = 0; i < ix.size(); ++i) { const size_t face = i/6; const auto& c = u.corner[face]; const auto& f = W.f[LOD][face]; for (int k = 0; k < 4; ++k) if ((uint32_t)f[k] == ix[i]) { P[W.chart[LOD][face]].ix.push_back((uint32_t)at[c[k]]); break; } }
    for (int c = 0; c < skin::kCharts; ++c) { if (P[c].ix.empty()) continue; for (Vtx& v : P[c].v) { v.u = v.a/P[c].W; v.v = v.b/P[c].H; }
        With k; G.atlas = skin::headChart(c); G.shade = kShadeSkin; G.w = nullptr; const bool pocket = c == skin::cEye || c == skin::cEyeL || c == skin::cMouth || c == skin::cNostril || c == skin::cNostrilL; G.dens = pocket ? .5f : 1.f;
        if (pocket) G.paint = [](const S&, M& m) { m.c = Vec3(.36f,.14f,.13f); m.r = .45f; }; else G.paint = paintSkin; finalizePiece(P[c]); }
}
static void addEyes() {
    for (int i = 0; i < 2; ++i) { Vec3 e = B.at("eye"); if (!i) e.x = -e.x; e = uneven(B, e); const float r = .0120f; TriMesh t; surfaceNets([e,r](const Vec3& p) { return length(p-e)-r; }, e-Vec3(.014f,.014f,.014f), e+Vec3(.014f,.014f,.014f), .0011f, t);
        With k; G.atlas = 1; G.shade = kShadeEye; G.w = rigid(B.rig.head); G.dens = 1.5f; G.paint = [e](const S& s, M& m) { const Vec3 d = normalize(s.P-e); const float a = std::acos(clampf(d.z,-1,1))*12.f; m.c = a < 2.0f ? Vec3(.03f,.03f,.03f) : a < 5.8f ? Vec3(.30f,.22f,.13f)*(1+.3f*noise(Vec3(std::atan2(d.y,d.x)*9,a,0))) : Vec3(.86f,.84f,.81f); m.r = .12f; }; ChartOptions co; co.lodErr[1] = .0003f; co.lodErr[2] = .0015f; addTriMesh(t, co); }
}
static Recipe anatomy_skin() {
    Recipe r; r.name = "anatomy_skin";
    r.setup = [] {
        const int seed = iparam("seed", 0, 0, 9999, "номер человека, 0 обычный"); Who w = personWho((uint32_t)seed, iparam("female", 0, 0, 1, "0 мужчина, 1 женщина") != 0);
        const int fig = iparam("figure", 0, 0, (int)Figure::Count - 1, "0 как есть, 1 худой, 2 бегун, 3 атлет, 4 бодибилдер, 5 силач, 6 полный, 7 очень полный"); if (fig) w.shape = figureShape((Figure)fig);
        const int mu = iparam("muscle", -1, -1, 200, "мышцы, %, -1 как есть"), fa = iparam("fat", -1, -1, 200, "жир, %, -1 как есть"), age = iparam("age", 0, 0, 90, "возраст, 0 как есть"), tense = iparam("tense", 0, 0, 100, "напряжение мышц, %");
        if (mu >= 0) w.shape.setMuscle(mu*.01f); if (fa >= 0) w.shape.fat = fa*.01f; if (age) w.age = (float)std::max(18, age); for (float& q : w.tense) q = tense*.01f;
        const int map = iparam("map", 0, 0, 4, "карты кожи головы: 0 нет, 1 наши, 2 скан, 3 фото, 4 смесь"), dark = iparam("dark", 0, 0, 1, "тёмная кожа");
        const bool real = iparam("real", 0, 0, 1, "0 временные кости и мышцы, 1 настоящие области") != 0;
        B = real ? person(w) : standin::person(w); Maps.reset(); if (map && real) { Maps.reset(new maps::Skin(B, maps::Tone::of(w.female, dark != 0), (maps::Way)(map-1))); if (!Maps->ok) { printf("[anatomy_skin] the skin maps found no pictures\n"); exit(1); } } skin::Sources src; if (!real) src.carve = standin::carve; else { src.dresses = true; src.filling = trunk::inside(B); src.carve = [](const Body& b, const Vec3& p, float d) { return face::formOf(b)->dress(p, d); }; } F.reset(new skin::Flesh(B, src)); W = skin::wear(*F); if (seed) skin::bend(W, [](const Vec3& p) { return uneven(B, p); }); U = skin::unwrapOf(W); if (U[0].uv.empty()) { printf("[anatomy_skin] the unwrap does not fit the cage: forge_test_anatomy_skin -bake\n"); std::exit(1); }
        printf("[anatomy_skin] fat and skin %.1f s, mesh %.1f s, %zu/%zu/%zu triangles, %d rays lost, %d turned over\n", F->seconds, W.seconds, W.f[0].size()*2, W.f[1].size()*2, W.f[2].size()*2, W.missed, W.tangled);
    };
    r.build = [] { addSkin(); addEyes(); };
    r.ao.sees = [](int) { return 1; }; r.ao.radius = [](const Piece&) { return .05f; };
    r.atlases = { {4096, 2048, "tex_anatomy_skin", "body"}, {4096, 2048, "tex_anatomy_skin_head", "head"} }; r.meshFile = "anatomy_skin.mesh"; r.partNames = { "body", "head" };
    r.view.title = "anatomy_skin"; r.view.poses = bent::kPoses; r.view.pose = [](int k, ViewPose& vp) { vp.bones = bent::palette(B.rig, k, B.who.female, k == bent::kSit || k == bent::kCrouch ? .6f : 0); };
    using namespace bent;
    r.view.shots = { {"o0_front",kOpened,0.f,.02f,4.4f,.92f,28}, {"o1_side",kOpened,1.5707f,.02f,4.4f,.92f,28}, {"o2_back",kOpened,3.1416f,.02f,4.4f,.92f,28}, {"b0_bind",kBind,-.5f,.03f,4.4f,.92f,28},
                     {"p0_sit",kSit,-.9f,.10f,3.9f,.85f,28}, {"p1_reach",kReach,-.3f,.04f,4.9f,1.10f,30}, {"p2_crouch",kCrouch,-1.0f,.10f,3.9f,.85f,28}, {"h0_face",kOpened,-.35f,.02f,1.0f,1.66f,22} };
    return r;
}
FORGE_MAIN(anatomy_skin)
