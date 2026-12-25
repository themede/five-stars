// anatomy_skin.cpp - is the skin of forge/lib/anatomy a body the game can wear?
// Build: forge\build.bat tests   Run: build\forge\forge_test_anatomy_skin.exe [0..7] [-bake]
// Man and woman as they are by default, then six figures from wasted to obese and
// one uneven person of 75 for both: closed, nothing turned over, the tape of section 6 of PLAN.md, one
// numbering, one unwrap, weights the game can read, joints that bend.
//   0..7    only the ordinary two and this one of the eight kinds
//   -bake   flatten the unwrap again and write skin_uv.inl (once, when the cage changes)
#include <cstdarg>
#include "../lib/anatomy/person.h"
namespace anat {
#include "../lib/anatomy/skin_pose.inl"
}
using namespace anat;
static int fails = 0;
static std::string line(const char* f, ...) { char b[900]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
struct Person { Who w; std::string name, log; int bad = 0; std::unique_ptr<skin::GameMesh> g; double seconds = 0;
    void ok(bool good, const std::string& s) { log += (good ? "  ok   " : "  FAIL ") + s + "\n"; bad += !good; } void say(const std::string& s) { log += "       " + s + "\n"; } };

static TriMesh meshOf(const std::vector<Vec3>& p, const std::vector<uint32_t>& ix, size_t n) { TriMesh t; for (size_t i = 0; i < n; ++i) { FV v; v.p = p[i]; t.v.push_back(v); } t.i = ix; return t; }
// Triangles that look away from the mean normal of their own corners.
static int turned(const std::vector<Vec3>& p, const skin::GameMesh& g, int level, std::string& where) {
    const std::vector<Vec3> q(p.begin(), p.begin()+g.count[level]), n = skin::normalsOf(q, g.f[level]); const auto ix = g.tris(level); int bad = 0; std::map<int,std::pair<int,Vec3>> at; for (size_t k = 0; k < ix.size(); k += 3) if (dot(cross(q[ix[k+1]]-q[ix[k]], q[ix[k+2]]-q[ix[k]]), n[ix[k]]+n[ix[k+1]]+n[ix[k+2]]) < 0) { ++bad; auto& a = at[g.chart[level][k/6]]; ++a.first; a.second = q[ix[k]]; } for (auto& a : at) where += line(" [island %d: %d, at %.3f %.3f %.3f]", a.first, a.second.first, a.second.second.x, a.second.second.y, a.second.second.z); return bad;
}
// Area of the hull of the cut by a plane, of what lies within `r` of `o` on charts `a` or `b`.
static float cutArea(const std::vector<Vec3>& p, const skin::GameMesh& g, const Vec3& o, const Vec3& n, float r, int a, int b) {
    const Vec3 X = normalize(std::fabs(n.x) < .9f ? cross(n, Vec3(1,0,0)) : cross(n, Vec3(0,1,0))), Y = cross(n, X); std::vector<std::pair<float,float>> q;
    for (size_t i = 0; i < g.f[0].size(); ++i) if (g.chart[0][i] == a || g.chart[0][i] == b) for (int k = 0; k < 4; ++k) { const Vec3 u = p[g.f[0][i][k]]-o, v = p[g.f[0][i][(k+1)%4]]-o; const float du = dot(u,n), dv = dot(v,n); if ((du < 0) != (dv < 0)) { const Vec3 c = lerp(u,v,du/(du-dv)); if (length(c) < r) q.push_back({dot(c,X),dot(c,Y)}); } }
    if (q.size() < 6) return 0; std::sort(q.begin(), q.end()); std::vector<std::pair<float,float>> h; for (int pass = 0; pass < 2; ++pass) { const size_t base = h.size(); for (auto& c : q) { while (h.size() >= base+2 && (h.back().first-h[h.size()-2].first)*(c.second-h[h.size()-2].second)-(h.back().second-h[h.size()-2].second)*(c.first-h[h.size()-2].first) <= 0) h.pop_back(); h.push_back(c); } h.pop_back(); std::reverse(q.begin(), q.end()); }
    float A = 0; for (size_t i = 0; i < h.size(); ++i) { const auto& c = h[i], & d = h[(i+1)%h.size()]; A += .5f*(c.first*d.second-c.second*d.first); } return std::fabs(A);
}
static void checkBends(Person& P, const Body& b, const skin::GameMesh& g);
static void checkFace(Person& P, const Body& b, const skin::GameMesh& g);
static void check(Person& P, bool usual) {
    const double t0 = forge::now(); const Body b = person(P.w); const double t1 = forge::now(); skin::Flesh f(b); P.g.reset(new skin::GameMesh(skin::wear(f))); if (P.w.v.noseBend || P.w.v.jawShift) skin::bend(*P.g, [&](const Vec3& p) { return uneven(b, p); }); const skin::GameMesh& g = *P.g; P.seconds = forge::now()-t1;
    P.ok(P.seconds < 60, line("bones and muscles %.1f s; skin %.1f s (%.1f fat and skin, %.1f mesh); %d cage rays of %zu found no skin", t1-t0, P.seconds, f.seconds, g.seconds, g.missed, g.count[2]));
    static const size_t shipped[3] = { 334020, 132202, 44648 };                      // the lightest of man, woman, ped_man, ped_woman, body and head together
    for (int l = 0; l < 3; ++l) { const auto ix = g.tris(l); const MeshStats s = meshStats(meshOf(g.opened(l), ix, g.count[l])); std::string at; const int a = turned(g.opened(l), g, l, at), c = turned(g.bind(l), g, l, at); int against = 0; for (size_t k = 0; k < ix.size(); k += 3) { const auto& q = g.bind(l); const auto& n = g.bindN(l); against += dot(cross(q[ix[k+1]]-q[ix[k]], q[ix[k+2]]-q[ix[k]]), n[ix[k]]+n[ix[k+1]]+n[ix[k+2]]) < 0; }
        P.ok(!s.openEdges && !s.nonManifold && !s.degenerate && s.euler == 2 && !a && !c && !against && ix.size()/3 <= shipped[l], line("level %d: %zu triangles (shipped %zu), open edges %zu, edges of three %zu, flat %zu, Euler %d; turned over %d, with the limbs down %d, against the normals the game gets %d%s", l, ix.size()/3, shipped[l], s.openEdges, s.nonManifold, s.degenerate, s.euler, a, c, against, at.c_str())); }
    std::string t; bool good = true; for (int i = 0; i < skin::kTapeCount; ++i) { const float w = skin::wantedGirth(skin::kTapes[i], P.w), q = skin::meshGirth(f, g, skin::kTapes[i]), to = usual ? w : std::max(w, f.bare[i]), e = q/to-1; const bool fine = std::fabs(e) < (usual ? .03f : i == 3 ? .09f : .05f);      // a very stout upper arm runs into the trunk at the height of its tape
        good &= fine; t += line("%s%s %.1f/%.1f%s", i ? ", " : "", skin::kTapes[i].name, q*100, w*100, f.bare[i] > w ? "(meat)" : ""); if (!fine) t += line(" OFF %+.1f%%", e*100); }
    P.ok(good, "tape, cm, got/wanted: " + t);
    float worst = 0; int odd = 0, shown = 0; for (auto& w : g.w) { float s = 0; for (int k = 0; k < 4; ++k) { s += w.w[k]; if (w.w[k] < 0 || w.b[k] < 0 || w.b[k] >= skin::kBonesHere) ++odd; const int q = skin::gameBone(w.b[k], g.female); if (q < 0 || (q >= 26 && !isFingerBone(q)) || q >= kFingerFirst+kFingerMatrices) ++odd; } worst = std::max(worst, std::fabs(s-1)); if (odd && !shown++) for (int k = 0; k < 4; ++k) P.say(line("bone %d (%d) share %g", w.b[k], skin::gameBone(w.b[k], g.female), w.w[k])); }
    P.ok(!odd && worst < 1e-4f, line("weights: four bones each, sums within %.0e of 1, %d bad", worst, odd));
    // bent the way the game bends
    auto pose = [&](int k, float fist = 0) { return bent::worn(g, bent::palette(b.rig, k, P.w.female, fist)); }; const auto rest = pose(bent::kBind), open = pose(bent::kOpened); float e0 = 0, e1 = 0; for (size_t i = 0; i < g.p.size(); ++i) { e0 = std::max(e0, length(rest[i]-g.p[i])); e1 = std::max(e1, length(open[i]-g.open[i])); }
    P.ok(e0 < 2e-5f && e1 < 5e-5f, line("the rig gives back the bind pose within %.3f mm and the open one within %.3f mm", e0*1000, e1*1000));
    const auto ix = g.tris(0); const float V = meshOf(open, ix, g.count[0]).volume();
    for (int k : { (int)bent::kSit, (int)bent::kReach, (int)bent::kCrouch }) { const auto m = bent::palette(b.rig, k, P.w.female, k == bent::kReach ? 0 : .8f); const auto p = bent::worn(g, m); const float v = meshOf(p, ix, g.count[0]).volume()/V; int torn = 0; Vec3 where; for (size_t i = 0; i < ix.size(); i += 3) for (int j = 0; j < 3; ++j) { const int a = ix[i+j], c = ix[i+(j+1)%3]; if (length(p[a]-p[c]) > 4*length(g.open[a]-g.open[c])+(usual ? .012f : .015f)) { ++torn; where = g.open[a]; } }
        // the cut through a joint along the bisector must keep most of the area the straight limb has there
        std::string s; float least = 9; auto joint = [&](const char* nm, int up, int lo, const Vec3& j, int c, float r) { auto dir = [&](int bone) { return normalize(bent::through(m[bone], j+Vec3(0,-1,0)) - bent::through(m[bone], j)); }; const Vec3 at = bent::through(m[lo], j), u = dir(up), d = dir(lo); const Vec3 n = normalizeSafe(u+d, u);
            const float A = cutArea(p, g, at, n, r, c, c)*std::fabs(dot(n,u)), B = cutArea(g.p, g, j, Vec3(0,1,0), r, c, c); s += line(", %s %.0f%%", nm, 100*A/B); least = std::min(least, A/B); };
        joint("elbow", b.rig.upperarm[1], b.rig.lowerarm[1], b.at("j_elbow"), skin::cArm, .13f); joint("knee", b.rig.thigh[1], b.rig.calf[1], b.at("j_knee"), skin::cLeg, .16f);
        P.ok(v > .93f && v < 1.07f && least > .65f && !torn, line("%s: volume %.1f%% of the open pose, edges torn %d (%.3f %.3f %.3f); what is left of the section at the%s", bent::name(k), v*100, torn, where.x, where.y, where.z, s.c_str()+1)); }
    checkBends(P, b, g); checkFace(P, b, g);
}
// Bent with the stored corrections: they must give back what the bones take, tear nothing and stay cheap.
static void checkBends(Person& P, const Body& b, const skin::GameMesh& g) {
    const auto set = skin::bendsOf(b.rig, g); const auto ix = g.tris(0); const float V = meshOf(g.open, ix, g.count[0]).volume();
    P.ok(set.bytes() < 900*1024 && set.seconds < 10, line("corrections of the bends: %zu KB, %.1f s", set.bytes()/1024, set.seconds));
    for (int k = bent::kSit; k < bent::kPoses; ++k) {
        const auto raw = bent::worn(g, bent::palette(b.rig, k, P.w.female, .8f)), p = bent::wornWell(g, set, b.rig, k, .8f); int torn = 0, bad = 0; Vec3 where(0,0,0);
        for (size_t i = 0; i < p.size(); ++i) if (!(lengthSq(p[i]) < 16)) ++bad;
        for (auto& q : g.f[0]) for (int e = 0; e < 4; ++e) { const int x = q[e], y = q[(e+1)%4]; const float a = length(p[x]-p[y]), was = length(raw[x]-raw[y]); if (a > .012f + 1.8f*was) { ++torn; where = g.p[x]; } }
        const float v = meshOf(p, ix, g.count[0]).volume()/V, r = meshOf(raw, ix, g.count[0]).volume()/V;
        P.ok(!bad && !torn && v > .95f && v < 1.05f, line("%s with corrections: volume %.1f%% (bones alone %.1f%%), edges torn %d (%.3f %.3f %.3f)", bent::name(k), v*100, r*100, torn, where.x, where.y, where.z)); }
}
// Blink, open mouth, smile on the mesh of the game.
static void checkFace(Person& P, const Body& b, const skin::GameMesh& g) {
    std::vector<uint8_t> in(g.p.size(), 0); for (size_t i = 0; i < g.f[0].size(); ++i) if (g.chart[0][i] == skin::cMouth || g.chart[0][i] == skin::cEye || g.chart[0][i] == skin::cEyeL) for (int v : g.f[0][i]) in[v] = 1;      // the linings of mouth and lids unfold out of sight and are no skin of the face
    const face::Mover M(b); const auto rest = skin::faced(M, g, face::Pose()); float still = 0; for (size_t i = 0; i < rest.size(); ++i) if (!in[i]) still = std::max(still, length(rest[i]-g.p[i]));
    P.ok(still < .0006f, line("a face at rest stays where it is (%.2f mm)", still*1e3f));
    const Vec3 e = b.at("eye"), lip = b.at("stomion"); for (const char* m : { "blink", "open", "wide", "smile", "laugh", "anger", "fear" }) {
        const auto p = skin::faced(M, g, face::mood(m)); int bad = 0, torn = 0; Vec3 where(0,0,0); float far_ = 0; for (size_t i = 0; i < p.size(); ++i) { const float d = length(p[i]-g.p[i]); if (!(d < .2f)) ++bad; if (!in[i]) far_ = std::max(far_, d); }
        for (auto& q : g.f[0]) for (int k = 0; k < 4; ++k) { const int x = q[k], y = q[(k+1)%4]; if (in[x] || in[y]) continue; const float a = length(p[x]-p[y]), was = length(rest[x]-rest[y]); if (a > .006f + 2.5f*was) { ++torn; where = g.p[x]; } }
        P.ok(!bad && !torn, line("face, %s: farthest %.0f mm, edges torn %d (%.3f %.3f %.3f)", m, far_*1e3f, torn, where.x, where.y, where.z)); }
    (void)e; (void)lip;
}
static void checkUnwrap(const skin::GameMesh& g, Person& P) {
    const auto u = skin::unwrapOf(g); if (u[1].uv.empty()) { P.ok(false, "unwrap: skin_uv.inl does not fit the cage, run with -bake"); return; }
    for (int l = 0; l < 3; ++l) { int flipped = 0; double all = 0, bad = 0; const float px = .0012f; std::map<int,std::pair<float,float>> size; for (size_t i = 0; i < u[l].uv.size(); ++i) { auto& s = size[u[l].chart[i]]; s.first = std::max(s.first, u[l].uv[i].first); s.second = std::max(s.second, u[l].uv[i].second); }
        std::map<int,std::vector<uint8_t>> ink; double box = 0; for (auto& s : size) { ink[s.first].assign(((size_t)(s.second.first/px)+2)*((size_t)(s.second.second/px)+2), 0); box += s.second.first*s.second.second; } size_t twice = 0, once = 0;
        for (size_t i = 0; i < g.f[l].size(); ++i) { const auto& f = g.f[l][i]; const auto& c = u[l].corner[i]; const int T[2][3] = {{0,1,2},{0,2,3}};
            for (auto& t : T) { const auto a = u[l].uv[c[t[0]]], b = u[l].uv[c[t[1]]], e = u[l].uv[c[t[2]]]; const float x1 = b.first-a.first, y1 = b.second-a.second, x2 = e.first-a.first, y2 = e.second-a.second, A = x1*y2-x2*y1; flipped += A <= 0;
                const Vec3 p = g.open[f[t[1]]]-g.open[f[t[0]]], q = g.open[f[t[2]]]-g.open[f[t[0]]]; const float L = std::max(1e-7f, length(p)), U = dot(p,q)/L, H = std::sqrt(std::max(1e-14f, lengthSq(q)-U*U)), a1 = x1/L, b1 = (x2-a1*U)/H, c1 = y1/L, d1 = (y2-c1*U)/H, S = a1*a1+b1*b1+c1*c1+d1*d1, D = a1*d1-b1*c1, k = std::sqrt(std::max(0.f, .5f*(S-std::sqrt(std::max(0.f,S*S-4*D*D))))); all += L*H; if (k < .5f) bad += L*H;
                auto& I = ink[g.chart[l][i]]; const int W = (int)(size[g.chart[l][i]].first/px)+2; const float x0 = std::min(a.first,std::min(b.first,e.first)), xx = std::max(a.first,std::max(b.first,e.first)), y0 = std::min(a.second,std::min(b.second,e.second)), yy = std::max(a.second,std::max(b.second,e.second));
                for (int y = (int)(y0/px); y <= (int)(yy/px); ++y) for (int x = (int)(x0/px); x <= (int)(xx/px); ++x) { const float X = (x+.5f)*px-a.first, Y = (y+.5f)*px-a.second, s = (X*y2-x2*Y)/A, r = (x1*Y-X*y1)/A; if (s > 1e-5f && r > 1e-5f && s+r < 1-1e-5f) { uint8_t& o = I[(size_t)y*W+x]; if (o) ++twice; else ++once; o = 1; } } } }
        P.ok(!flipped && twice < once*.0005 && bad < all*.05, line("unwrap of level %d: %zu places, turned over %d, covered twice %.3f%%, under half scale %.2f%% of the skin, islands fill %.0f%% of their boxes (%.2f m2)", l, u[l].uv.size(), flipped, 100.0*twice/once, 100*bad/all, 100*once*px*px/box, box)); }
}

// The rule for levels and maps: it speaks of the real meshes, does not flicker, and a street of 100 people fits.
static void checkCost(Person& p) {
    bool same = true; for (int l = 0; l < 3; ++l) same &= (int)p.g->tris(l).size()/3 == skin::kLevels[l].triangles; p.ok(same, "triangles of the three levels as skin_cost.inl says");
    int turns = 0, l = skin::levelFor(600); for (int i = 0; i < 200; ++i) { const int n = skin::levelFor(520 + 40*std::sin(i*.7f), l); turns += n != l; l = n; } p.ok(turns <= 1, "a person at the border of two levels does not flicker (" + std::to_string(turns) + ")");
    std::vector<float> away; for (int i = 0; i < 100; ++i) away.push_back(1.5f*std::pow(60.f, i/99.f));      // 1.5 to 90 m, thinning out with the distance
    const auto c = skin::costOf(away, 1440, 50*kPi/180, 6); char s[200]; snprintf(s, sizeof s, "100 people at 1440 lines: %d near, %d middle, %d far, %.1f M triangles, maps %.0f MB, points %.0f MB", c.people[0], c.people[1], c.people[2], c.triangles/1e6, c.maps, c.points); p.ok(c.triangles < 9e6 && c.maps < 512, s);
}
int main(int argc, char** argv) {
    bool bake = false; int only = -1; for (int i = 1; i < argc; ++i) { if (!strcmp(argv[i], "real")) {} else if (argv[i][0] >= '0' && argv[i][0] <= '7') only = atoi(argv[i]); else if (!strcmp(argv[i], "-bake")) bake = true; else { printf("what is '%s'?\n", argv[i]); return 1; } }
    std::vector<Person> all; for (int k = 0; k < (bake ? 1 : 8); ++k) if (!k || only < 0 || k == only) for (int f = 0; f < 2; ++f) { static const char* name[] = { "as usual", "wasted and dry", "thin", "bodybuilder", "strongman", "stout", "obese", "person 3, 75 years" };
        Person p; if (k == 7) { p.w = personWho(3, f != 0); p.w.age = 75; } p.w.female = f != 0; const Figure fig[] = { Figure::Ordinary, Figure::Ordinary, Figure::Thin, Figure::Bodybuilder, Figure::Strongman, Figure::Stout, Figure::Obese }; if (k && k < 7) p.w.shape = figureShape(fig[k]); if (k == 1) { p.w.shape.setMuscle(0); p.w.shape.fat = 0; }
        p.name = std::string(f ? "woman, " : "man, ") + name[k]; all.push_back(std::move(p)); }
    const double t0 = forge::now(); for (size_t i = 0; i < all.size(); i += 2) { std::thread a([&] { check(all[i], i < 2); }), b([&] { check(all[i+1], i < 2); }); a.join(); b.join(); }
    if (bake) { const auto u = skin::flatten({all[0].g.get(), all[1].g.get()}); const std::string at = (std::filesystem::path(__FILE__).parent_path()/".."/"lib"/"anatomy"/"skin_uv.inl").string(); const bool good = skin::bakeUnwrap(u, at.c_str()); printf("%s %s, %zu places, %.0f s\nbuild the test again and run it\n", good ? "wrote" : "could NOT write", at.c_str(), u.uv.size(), forge::now()-t0); return good ? 0 : 1; }
    checkCost(all[0]); for (auto& p : all) { bool same = true; for (int l = 0; l < 3; ++l) same &= p.g->f[l] == all[0].g->f[l] && p.g->chart[l] == all[0].g->chart[l]; if (&p != &all[0]) p.ok(same, "the same vertices, faces and islands as the first man"); if (&p < &all[2]) checkUnwrap(*p.g, p); printf("%s\n%s", p.name.c_str(), p.log.c_str()); fails += p.bad; }
    printf("%d failed, %.0f s\n", fails, forge::now()-t0); return fails ? 1 : 0;
}
