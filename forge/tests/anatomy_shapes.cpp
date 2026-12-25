// anatomy_shapes.cpp - can one mesh and a few stored bodies stand in for everybody?
// Build: forge\build.bat tests   Run: build\forge\forge_test_anatomy_shapes.exe [man | woman] [real]
// Builds the stored set of skin_mix.inl for each sex, then measures it against
// bodies built directly: figures 1..7, people 1..6, old and tense ones. Also a
// half-and-half mix of two people and the way Thin - Stout - Bodybuilder in small
// steps. About two minutes for one sex.
#include <cstdarg>
#include "../lib/anatomy/person.h"
namespace anat {
#include "../lib/anatomy/skin_standin.inl"
#include "../lib/anatomy/skin_pose.inl"
}
using namespace anat;
static int fails = 0; static bool real = false;
static void ok(bool good, const std::string& s) { printf("  %s %s\n", good ? "ok  " : "FAIL", s.c_str()); fflush(stdout); fails += !good; }
static std::string line(const char* f, ...) { char b[900]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static skin::GameMesh direct(const Who& w) { const Body b = real ? person(w) : standin::person(w); skin::Sources s; if (!real) s.carve = standin::carve; return skin::wear(skin::Flesh(b, s)); }

struct Sound { int turned = 0, open = 0; float small = 0; };     // small: share of the skin drawn at under half the scale of the unwrap
static Sound soundness(const skin::GameMesh& g, const std::array<skin::Unwrap,3>& u) {
    Sound o; for (int l = 0; l < 3; ++l) { const auto ix = g.tris(l);
        for (int k = 0; k < 2; ++k) { const auto& p = k ? g.opened(l) : g.bind(l); const auto n = skin::normalsOf(p, g.f[l]); for (size_t i = 0; i < ix.size(); i += 3) o.turned += dot(cross(p[ix[i+1]]-p[ix[i]], p[ix[i+2]]-p[ix[i]]), n[ix[i]]+n[ix[i+1]]+n[ix[i+2]]) <= 0; }
        TriMesh t; for (auto& p : g.opened(l)) { FV v; v.p = p; t.v.push_back(v); } t.i = ix; const auto s = meshStats(t); o.open += (int)(s.openEdges + s.nonManifold) + (s.euler != 2); }
    double all = 0, bad = 0; for (size_t i = 0; i < g.f[0].size(); ++i) { const auto& f = g.f[0][i]; const auto& c = u[0].corner[i]; for (int k = 1; k < 3; ++k) { const auto a = u[0].uv[c[0]], b = u[0].uv[c[k]], e = u[0].uv[c[k+1]]; const float in = std::fabs((b.first-a.first)*(e.second-a.second)-(e.first-a.first)*(b.second-a.second)), out = length(cross(g.open[f[k]]-g.open[f[0]], g.open[f[k+1]]-g.open[f[0]])); all += out; if (in < .25f*out) bad += out; } }
    o.small = (float)(bad/all); return o;
}
struct Error { float rms = 0, p95 = 0, most = 0; Vec3 at; };
static Error compare(const skin::GameMesh& a, const skin::GameMesh& b) {      // how far the surfaces part, along the normal
    const auto n = skin::normalsOf(b.open, b.f[0]); std::vector<float> e(b.open.size()); double s = 0; Error o; for (size_t i = 0; i < e.size(); ++i) { e[i] = std::fabs(dot(a.open[i]-b.open[i], n[i])); s += e[i]*e[i]; if (e[i] > o.most) { o.most = e[i]; o.at = b.open[i]; } }
    o.rms = (float)std::sqrt(s/e.size()); std::nth_element(e.begin(), e.begin()+e.size()*95/100, e.end()); o.p95 = e[e.size()*95/100]; return o;
}
static void look(bool f, const skin::ShapeSet& S) {
    printf("%s\n", f ? "woman" : "man"); const auto u = skin::unwrapOf(S.like); if (u[0].uv.empty()) { ok(false, "the unwrap does not fit the cage"); return; }
    size_t most = 0; std::string t; for (int i = 0; i < skin::kShapes; ++i) { t += line("%s%s %zu", i ? ", " : "", skin::shapeName(i), S.s[i].bytes()/1024); most = std::max(most, S.s[i].bytes()); } size_t m = 0; for (auto& q : S.mask) m += q.size();
    ok(S.bytes() < 16u<<20, line("%d stored bodies and %d masks: %.1f MB for all three levels, the largest %zu KB, masks %zu KB; KB each: %s", skin::kShapes, (int)kMuscleGroups, S.bytes()/1048576.f, most/1024, m/1024, t.c_str()));
    struct Case { std::string name; Who w; skin::GameMesh g; }; std::vector<Case> C; static const char* fig[] = { "ordinary","thin","runner","athlete","bodybuilder","strongman","stout","obese" };
    auto add = [&](const std::string& n, Who w) { w.female = f; C.push_back({n, w, {}}); }; for (int i = 1; i < 8; ++i) { Who w; w.shape = figureShape((Figure)i); add(fig[i], w); } for (int i = 1; i < 7; ++i) add(line("person %d", i), personWho(i, f)); { Who w; w.age = 60; add("60 years", w); } { Who w; w.shape = figureShape(Figure::Athlete); for (float& q : w.tense) q = 1; add("tense athlete", w); }
    std::atomic<int> next{0}; auto run = [&] { for (int i; (i = next++) < (int)C.size();) C[i].g = direct(C[i].w); }; std::thread a(run), b(run); a.join(); b.join();
    for (auto& c : C) {
        bool same = true; for (int l = 0; l < 3; ++l) same &= c.g.f[l] == S.like.f[l] && c.g.chart[l] == S.like.chart[l]; same &= c.g.w.size() == S.like.w.size() && !memcmp(c.g.w.data(), S.like.w.data(), c.g.w.size()*sizeof(BW));
        const skin::Shape head = S.head(c.g, skin::mixed(S, c.w)); const auto g = skin::mixed(S, c.w, &head); const Error e = compare(g, c.g); const Sound d = soundness(c.g, u), s = soundness(g, u); const float V = skin::volumeOf(c.g), v = skin::volumeOf(g);
        ok(same && !d.turned && !d.open && d.small < .06f && !s.turned && !s.open && s.small < .06f && e.rms < .003f && e.p95 < .006f && std::fabs(v/V-1) < .03f,
           line("%-13s %5.1f l, %3.0f kg at 1.80 m; built: turned %d, unwrap under half scale %.1f%%; mixed in %3.0f ms: turned %d, off by rms %.1f, 95%% %.1f, most %.0f mm (%.2f %.2f %.2f), volume %+.1f%%, head %zu KB%s", c.name.c_str(), V*1000, skin::weightOf(V, c.w), d.turned, d.small*100, g.seconds*1000, s.turned, e.rms*1000, e.p95*1000, e.most*1000, e.at.x, e.at.y, e.at.z, (v/V-1)*100, head.bytes()/1024, same ? "" : "; NOT the same faces and weights")); }
    // two people half and half, of the built meshes themselves
    for (auto q : { std::pair<int,int>{8,11}, {0,6}, {3,6} }) { auto g = C[q.first].g; const auto& h = C[q.second].g; for (size_t i = 0; i < g.p.size(); ++i) g.p[i] = (g.p[i]+h.p[i])*.5f; for (int l = 0; l < 2; ++l) for (size_t i = 0; i < g.coarse[l].p.size(); ++i) g.coarse[l].p[i] = (g.coarse[l].p[i]+h.coarse[l].p[i])*.5f;
        for (int l = 0; l < 3; ++l) { auto* c = l ? &g.coarse[l-1] : nullptr; skin::bothPoses(g.count[l], g.f[l], S.at[l], g.swing, l ? c->p : g.p, l ? c->n : g.n, l ? c->open : g.open, l ? c->openN : g.openN); } const Sound s = soundness(g, u); ok(!s.turned && !s.open && s.small < .06f, line("half %s, half %s: turned %d, open %d, %.1f l", C[q.first].name.c_str(), C[q.second].name.c_str(), s.turned, s.open, skin::volumeOf(g)*1000)); }
    // eat, then train: nothing may jump
    const BodyShape way[3] = { figureShape(Figure::Thin), figureShape(Figure::Stout), figureShape(Figure::Bodybuilder) }; std::vector<Vec3> was; float jump = 0, share = 0; Vec3 where; int bad = 0; const int n = 24;
    for (int i = 0; i <= 2*n; ++i) { const int k = std::min(1, i/n); const float t = (float)(i-k*n)/n; Who w; w.female = f; for (int g = 0; g < kMuscleGroups; ++g) w.shape.muscle[g] = lerpf(way[k].muscle[g], way[k+1].muscle[g], t); w.shape.fat = lerpf(way[k].fat, way[k+1].fat, t);
        const auto g = skin::mixed(S, w); const Sound s = soundness(g, u); bad += s.turned + s.open; if (i) { float step = 0; for (size_t j = 0; j < was.size(); ++j) { const float d = length(g.p[j]-was[j]); if (d > step) { step = d; if (d > jump) where = g.p[j]; } } jump = std::max(jump, step); size_t far_ = 0; for (size_t j = 0; j < was.size(); ++j) far_ += length(g.p[j]-was[j]) > .006f; share = std::max(share, (float)far_/was.size()); } was = g.p; }
    ok(!bad && jump < .012f, line("thin to stout to bodybuilder in %d steps: turned %d, the largest move of a point in one step %.1f mm (%.2f %.2f %.2f), over 6 mm at most %.2f%% of the points", 2*n, bad, jump*1000, where.x, where.y, where.z, share*100));
}
int main(int argc, char** argv) {
    int only = -1; for (int i = 1; i < argc; ++i) { if (!strcmp(argv[i], "man")) only = 0; else if (!strcmp(argv[i], "woman")) only = 1; else if (!strcmp(argv[i], "real")) real = true; else { printf("what is '%s'?\n", argv[i]); return 1; } }
    const double t0 = forge::now(); std::unique_ptr<skin::ShapeSet> S[2];
    for (int f = 0; f < 2; ++f) if (only < 0 || only == f) { S[f].reset(new skin::ShapeSet(skin::shapesOf(f != 0, direct, f && S[0] ? S[0].get() : nullptr))); look(f != 0, *S[f]); }
    if (S[0] && S[1]) { bool same = true; for (int l = 0; l < 3; ++l) same &= S[0]->like.f[l] == S[1]->like.f[l]; same &= !memcmp(S[0]->like.w.data(), S[1]->like.w.data(), S[0]->like.w.size()*sizeof(BW)); ok(same, "man and woman share faces and weights to the bit"); }
    printf("%d failed, %.0f s\n", fails, forge::now()-t0); return fails ? 1 : 0;
}
