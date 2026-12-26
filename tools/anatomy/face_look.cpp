// face_look.cpp - close pictures of the face without the graphics card: marches rays through the fields.
// The head under the face is a private stand-in made of our own horizontal sections, only for looking:
// the real one comes from the skull, its muscles and skin.h.
//   tools\anatomy\face_look.bat out.png [-f] [-seed N] [-figure 1..7] [-descent 1..6] [-parts] [-real] [-only part,part] [-mesh] [-lids] [-sizes] [-moves] [-pose smile,wide,.. | all [-close] [-fresh]] [-uneven] [-size N] [-shots head|eye|nose|mouth|ear|teeth|all] [key=value ...]
#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>
#include "../../forge/core/image.h"
#include "../../forge/lib/anatomy/person.h"
#include "old_skin.h"
using namespace anat;

// Radius of the skin round the y axis, by height and by angle from the front.
struct Head {
    std::vector<float> ys; std::vector<std::vector<float>> r; bool f;
    explicit Head(bool female) : f(female) {
        const float t[][12] = { // y, then mm at 0 15 30 45 60 75 90 105 120 150 180 degrees
            {1480, 56,57,60,64,68,70,70,70,68,64,62}, {1520, 54,55,57,58,60,61,61,62,62,62,63}, {1548, 56,56,56,56,57,57,57,58,59,63,65}, {1562, 66,64,58,55,55,55,55,57,59,64,67},
            {1574, 90,81,64,56,54,54,54,57,60,65,69}, {1586, 100,92,75,63,57.5f,56,56,58.5f,61,67,72}, {1598, 100.5f,93.5f,80,69.5f,62.5f,59.5f,58.5f,60,62,69,76}, {1610, 98.5f,95,84,73.5f,66,61.5f,60,61,64,72,80}, {1622, 102,98.5f,87.5f,74.5f,66.5f,62.5f,62,63,66,76,85},
            {1634, 103,101,91,77.5f,69,64.5f,64,65,69,80,89}, {1646, 102,101,93.5f,82.5f,73.5f,67.5f,66,67,72,84,92.5f}, {1658, 97,98,95,87,77.5f,70.5f,67.5f,69,75,87,95}, {1670, 94,97,96,88.5f,79,71.5f,69,71,78,90,96.5f}, {1682, 94,96,95,86.5f,76,71,70,73,80,92,97},
            {1694, 98,96,95.5f,86.5f,75,71,71,75,82,93,97}, {1706, 104.5f,102.5f,98,87.5f,76,72,72.5f,77,84,94,97}, {1718, 106,104,98.5f,87.5f,77.5f,73,74,79,86,95,96.5f}, {1735, 104,102.5f,97.5f,88,78.5f,74.5f,75.5f,80,87,95,95.5f}, {1755, 98,97,93,85.5f,77.5f,74,75,79,85,91.5f,92}, {1775, 85,84.5f,82,76.5f,70,67.5f,68,72,77,82,82.5f}, {1785, 74,73.5f,71.5f,67,61.5f,59.5f,60,63.5f,68,72,72.5f}, {1795, 59,58.5f,57,54,50,48.5f,49,51,54.5f,57.5f,58}, {1802, 43,43,42,40,37,36,36,38,40,42,43}, {1806.5f, 27,27,26,25,23,22,22,23,25,26,27}, {1809, 1,1,1,1,1,1,1,1,1,1,1} };
        for (auto& q : t) { ys.push_back(q[0]*.001f); std::vector<float> l; for (int i = 1; i < 12; ++i) l.push_back(q[i]*.001f); if (f) { const float y = q[0]; for (int i = 0; i < 11; ++i) { const float jaw = 1 - step01(1600, 1665, y); l[i] *= y < 1555 ? .86f : (i < 3 ? .985f : .965f) - .035f*jaw*(i > 2 ? 1 : .3f); } if (y > 1700 && y < 1712) l[0] *= .985f, l[1] *= .985f; } r.push_back(l); }
    }
    static float step01(float a, float b, float x) { return face::step01(a, b, x); }
    float row(int j, float a) const { static const float g[11] = {0,15,30,45,60,75,90,105,120,150,180}; const auto& l = r[std::clamp(j, 0, (int)r.size()-1)]; int i = 0; while (i < 9 && a > g[i+1]) ++i; auto q = [&](int k) { return l[k < 0 ? -k : k > 10 ? 20-k : k]; }; return Loft::cr(q(i-1), q(i), q(i+1), q(i+2), (a-g[i])/(g[i+1]-g[i])); }
    float radius(float a, float y) const { int j = 0; const int n = (int)ys.size(); while (j < n-2 && y > ys[j+1]) ++j; const float t = saturate((y-ys[j])/(ys[j+1]-ys[j])); return Loft::cr(row(j-1,a), row(j,a), row(j+1,a), row(j+2,a), t); }
    // The stand-in of another person: the typical head stretched by hand, and the marks of the bone with it. Spreads by guess:
    // only here to try the face on other skulls until the real one varies.
    Variation v; float fat = .3f; static constexpr float kY = 1.673f;
    float wide(float y) const { const float top = 1 + .036f*v.headWidth, cheek = 1 + .037f*v.cheekWidth, jaw = 1 + .05f*v.jawWidth; return lerpf(lerpf(jaw, cheek, step01(1.600f, 1.655f, y)), top, step01(1.675f, 1.730f, y)); }
    float tall(float s) const { return s > 0 ? 1 + .04f*v.headHeight : 1 + .05f*v.faceLength; }
    float ahead(float y) const { return .0030f*v.chin*face::bump(y - 1.580f, .016f) + .0018f*v.bite*face::bump(y - 1.622f, .020f) + .0016f*v.brow*face::bump(y - 1.707f, .009f) + .0030f*v.forehead*step01(1.72f, 1.77f, y); }
    Vec3 to(const Vec3& p) const { return Vec3(p.x*wide(p.y), kY + (p.y-kY)*tall(p.y-kY), p.z*(1 + .033f*v.headLength) + (p.z > 0 ? ahead(p.y)*saturate(p.z/.06f) : 0)); }
    Vec3 from(const Vec3& q) const { const float y = kY + (q.y-kY)/tall(q.y-kY), k = 1 + .033f*v.headLength; float z = q.z/k; if (z > 0) { const float a = ahead(y); z = q.z/(k + a/.06f); if (z > .06f) z = (q.z - a)/k; } return Vec3(q.x/wide(y), y, z); }
    void move(Body& b) {
        const bool f = b.who.female; auto typical = [&](const char* n, Vec3 m, Vec3 w) { b.mark(n, f ? w : m); };
        typical("nasion", Vec3(0,1.6990f,.0975f), Vec3(0,1.6980f,.0955f)); typical("nose_spine", Vec3(0,1.6490f,.0965f), Vec3(0,1.6504f,.0955f)); typical("nose_side", Vec3(.0127f,1.6580f,.0900f), Vec3(.0120f,1.6589f,.0891f));
        typical("bite_front", Vec3(0,1.6190f,.0970f), Vec3(0,1.6228f,.0960f)); typical("bite_canine", Vec3(.0190f,1.6190f,.0880f), Vec3(.0180f,1.6228f,.0871f)); typical("ear_canal", Vec3(.0620f,1.6720f,-.0060f), Vec3(.0586f,1.6720f,-.0059f));
        for (const char* n : { "nasion","nose_spine","nose_side","bite_front","bite_canine","ear_canal","eye","zygoma","jaw_angle","chin" }) b.mark(n, to(b.at(n))); Vec3 e = b.at("eye"); e.x += .0013f*v.eyeSpacing; b.mark("eye", e); faceMarks(b);
    }
    // fat on cheek, under the jaw and at the temple, hollows when there is none
    float plump(const Vec3& p) const { const float x = std::fabs(p.x), a = fat - .3f; auto at = [&](float X, float Y, float Z, float r) { return std::exp(-lengthSq(Vec3(x-X, p.y-Y, p.z-Z))/sq(r)); }; const float cheek = at(.050f,1.632f,.058f,.024f), jowl = at(.040f,1.592f,.055f,.028f); return a > 0 ? a*(.0060f*cheek + .0065f*jowl + .0022f) : a*(.016f*cheek + .006f*jowl + .003f); }
    Sampled2 map; void bake() { map.build([this](float a, float y) { return radius(clampf(a*1000, 0, 180), y); }, 0, 1.47f, .1801f, 1.809f, .0005f);
        for (int k = 0; k < 90; ++k) { const auto o = map.d; const int n = map.nx; auto v = [&](int i, int j) { return o[(size_t)std::clamp(j, 0, map.ny-1)*n + std::clamp(i, 0, n-1)]; }; for (int j = 0; j < map.ny; ++j) for (int i = 0; i < n; ++i) map.d[(size_t)j*n + i] = .5f*v(i,j) + .125f*(v(i-1,j)+v(i+1,j)+v(i,j-1)+v(i,j+1)); } }
    // -real: the bones, muscles and fat of the region, 3.5 mm of skin and fat over them, kept on a grid of 1.5 mm.
    std::vector<float> g; int gx = 0, gy = 0, gz = 0; Vec3 g0; const float gh = .0015f;
    void flesh(const Body& b) {
        const Field u = unite(b, [](const Part& q) { return q.side != 0 && q.layer != Layer::Tooth && q.layer != Layer::Eye && q.layer != Layer::Skin && q.name.compare(0, 5, "nose_") && q.name != "platysma"; }, .010f);
        g0 = Vec3(-.003f, 1.48f, -.115f); gx = 66; gy = 224; gz = 168; g.resize((size_t)gx*gy*gz); std::atomic<int> n{0}; auto w = [&] { for (int k; (k = n++) < gz; ) for (int j = 0; j < gy; ++j) for (int i = 0; i < gx; ++i) g[((size_t)k*gy + j)*gx + i] = u(g0 + Vec3((float)i, (float)j, (float)k)*gh) - .0035f; };
        std::vector<std::thread> t; for (int i = 0; i < 10; ++i) t.emplace_back(w); for (auto& q : t) q.join();
    }
    float grid(Vec3 p) const { p.x = std::fabs(p.x); const Vec3 q = (p - g0)*(1/gh), c(clampf(q.x, 0, gx-1.01f), clampf(q.y, 0, gy-1.01f), clampf(q.z, 0, gz-1.01f)); const int i = (int)c.x, j = (int)c.y, k = (int)c.z; const float u = c.x-i, v = c.y-j, t = c.z-k; auto at = [&](int a, int b, int e) { return g[((size_t)(k+e)*gy + j+b)*gx + i+a]; };
        return lerpf(lerpf(lerpf(at(0,0,0),at(1,0,0),u), lerpf(at(0,1,0),at(1,1,0),u), v), lerpf(lerpf(at(0,0,1),at(1,0,1),u), lerpf(at(0,1,1),at(1,1,1),u), v), t) + length(q - c)*gh; }
    float operator()(const Vec3& w) const {
        if (!g.empty()) return grid(w);
        const Vec3 p = from(w); return typical(p)*.93f - plump(p); }
    float typical(const Vec3& p) const {
        const float x = std::fabs(p.x), a = std::atan2(x, p.z)*.18f/kPi, rho = std::sqrt(x*x + p.z*p.z), y = clampf(p.y, 1.471f, 1.8085f), q = map(a, y);
        const float dy = (map(a, y+.002f) - map(a, y-.002f))/.004f, da = (map(std::min(.18f, a+.002f), y) - map(std::max(0.f, a-.002f), y))/(.004f/.18f*kPi)/std::max(.02f, q);
        const float d = (rho - q)/std::sqrt(1 + dy*dy + da*da); return p.y > 1.8085f ? std::max(d, p.y - 1.8085f) : std::max(d, 1.471f - p.y);
    }
};
struct Shot { const char* name; float yaw, pitch; Vec3 at; float span; };
#include "face_look_pose.inl"

int main(int argc, char** argv) {
    if (argc < 2) { printf("face_look out.png [-f] [-parts] [-real] [-only part,part] [-mesh] [-lids] [-sizes] [-moves] [-uneven] [-size N] [-shots name] [key=value]\n"); return 1; }
    Who w; bool fat = false, parts = false, mesh = false, lids = false, sizes = false, moves = false, crooked = false, real = false; int size = 640, seed = 0, figure = 0, descent = 0; std::string want = "head", only, oldWho, pose; bool close = false, fresh = false; std::vector<std::pair<std::string,float>> set;
    for (int i = 2; i < argc; ++i) { std::string a = argv[i]; if (a == "-f") w.female = true; else if (a == "-parts") parts = true; else if (a == "-real") real = true; else if (a == "-skin") real = fat = true; else if (a == "-old") oldWho = argv[++i]; else if (a == "-only") { only = argv[++i]; parts = true; } else if (a == "-mesh") mesh = true; else if (a == "-lids") lids = true; else if (a == "-pose") pose = argv[++i], real = fat = true; else if (a == "-close") close = true; else if (a == "-fresh") fresh = true; else if (a == "-sizes") sizes = true; else if (a == "-moves") moves = true; else if (a == "-uneven") crooked = true; else if (a == "-descent") descent = atoi(argv[++i]); else if (a == "-seed") seed = atoi(argv[++i]); else if (a == "-figure") figure = std::clamp(atoi(argv[++i]), 0, (int)Figure::Count - 1); else if (a == "-size") size = atoi(argv[++i]); else if (a == "-shots") want = argv[++i]; else { const size_t e = a.find('='); if (e == std::string::npos) { printf("what is '%s'?\n", argv[i]); return 1; } set.push_back({a.substr(0,e), (float)atof(a.c_str()+e+1)}); } }
    const auto t0 = std::chrono::steady_clock::now();
    w = personWho((uint32_t)seed, w.female); if (figure) w.shape = figureShape((Figure)figure); Variation& v = w.v; face::descend(v, (face::Descent)std::clamp(descent, 0, (int)face::Descent::Count - 1)); float eyeOpen = 1;
    for (auto& s : set) { std::map<std::string,float*> k = { {"eyeOpen",&eyeOpen},{"fat",&w.shape.fat},{"age",&w.age},{"noseLength",&v.noseLength},{"noseWidth",&v.noseWidth},{"noseBridge",&v.noseBridge},{"noseTip",&v.noseTip},{"eyeSize",&v.eyeSize},{"eyeTilt",&v.eyeTilt},{"lidFold",&v.lidFold},{"lips",&v.lips},{"mouthWidth",&v.mouthWidth},{"earSize",&v.earSize},{"headLength",&v.headLength},{"headWidth",&v.headWidth},{"faceLength",&v.faceLength},{"cheekWidth",&v.cheekWidth},{"jawWidth",&v.jawWidth},{"chin",&v.chin},{"brow",&v.brow},{"eyeSpacing",&v.eyeSpacing},{"bite",&v.bite},{"noseBend",&v.noseBend},{"jawShift",&v.jawShift},{"eyeLevel",&v.eyeLevel},{"cheekUneven",&v.cheekUneven} }; if (!k.count(s.first)) { printf("no knob %s\n", s.first.c_str()); return 1; } *k[s.first] = s.second; }
    Body b; b.who = w; b.rig.build(); landmarks(b); Head head(w.female); head.v = w.v; head.fat = w.shape.fat; if (!real) head.move(b); if (real) { skull::bones(b); skull::muscles(b); } face::soft(b, eyeOpen); const face::Form& form = *face::formOf(b);
    if (mesh) {                                              // every part on a grid of 0.7 mm; -only takes some of them
        for (const Part& p : b.parts) { if (p.side == 0 || (!only.empty() && ("," + only + ",").find("," + p.name + ",") == std::string::npos)) continue;
            TriMesh m; surfaceNets(p.f, p.lo, p.hi, .0007f, m); const MeshStats a = meshStats(m); std::map<std::pair<uint32_t,uint32_t>,int> way; int turned = 0; Vec3 at(0,0,0);
            for (size_t k = 0; k+2 < m.i.size(); k += 3) for (int e = 0; e < 3; ++e) if (++way[{m.i[k+e], m.i[k+(e+1)%3]}] == 2) { if (!turned++) at = m.v[m.i[k+e]].p; }      // an edge walked twice the same way: one of its triangles is turned over
            // open: used by one triangle only. meshStats is stricter, it leaves out needle triangles and then calls their edges open
            size_t open = 0; for (auto& e : way) open += e.second == 1 && !way.count({e.first.second, e.first.first});
            // the volume is taken about the part itself: from the ground, 1.7 m below, one turned triangle outweighs a whole lid
            const Vec3 o = (p.lo + p.hi)*.5f; for (auto& x : m.v) x.p = x.p - o; const double vol = m.volume()*1e6;
            printf("%-13s %6zu tris, open %zu, edges of 3+ %zu, turned %d, volume %.2f ml%s", p.name.c_str(), a.tris, open, a.nonManifold, turned, vol, vol <= 0 ? " INSIDE OUT" : ""); if (turned) printf(" at %.1f %.1f %.1f mm", at.x*1000, at.y*1000, at.z*1000); printf("\n"); }
        return 0; }
    if (lids) {                                              // do the lids still lie on the ball after uneven()? The gap to the moved ball, and to a true ball at the moved middle
        const Part* ball = nullptr; for (const Part& p : b.parts) if (p.name == "eyeball" && p.side == 1) ball = &p; const Vec3 c = b.at("eye"); const float R = form.eye.R; float out = 0; int bad = 0;
        for (const Part& p : b.parts) if (p.side == 1 && (p.name == "upper_lid" || p.name == "lower_lid")) { TriMesh m; surfaceNets(p.f, p.lo, p.hi, .0007f, m);
            float a0 = 1, a1 = 0, b0 = 1, b1 = 0, s0 = 1, s1 = 0; int n = 0, loose = 0;
            for (auto& q : m.v) { const float g = ball->f(q.p); if (std::fabs(p.f(q.p)) > .05e-3f) { ++loose; continue; } if (std::fabs(g) > .0006f) continue; ++n; const Vec3 foot = q.p - normalOf(ball->f, q.p)*g; a0 = std::min(a0, g); a1 = std::max(a1, g);
                for (float s : { 1.f, -1.f }) { auto w = [&](const Vec3& x) { return uneven(b, Vec3(x.x*s, x.y, x.z)); }; const Vec3 P = w(q.p), F = w(foot), N = normalize(Vec3(normalOf(ball->f, foot).x*s, normalOf(ball->f, foot).y, normalOf(ball->f, foot).z)); const float h = dot(P - F, N), t = length(q.p - (c + Vec3(0,0,5*face::mm))) < 8.6f*face::mm ? h : length(P - w(c)) - R; b0 = std::min(b0, h); b1 = std::max(b1, h); s0 = std::min(s0, t); s1 = std::max(s1, t); } }
            const bool ok = n > 100 && b0 > -.05e-3f && b1 < .7e-3f; bad += !ok; printf("[%s] %s: %d points by the ball, gap %.3f .. %.3f mm, uneven %.3f .. %.3f, to a true ball %.3f .. %.3f; %d points of the mesh off their own surface\n", ok ? " ok " : "FAIL", p.name.c_str(), n, a0*1000, a1*1000, b0*1000, b1*1000, s0*1000, s1*1000, loose); }
        for (float s : { 1.f, -1.f }) for (int i = 0; i < 4000; ++i) { const float y = 1 - 2*(i + .5f)/4000, r = std::sqrt(1 - y*y), f = i*2.39996f; const Vec3 q = c + Vec3(r*std::cos(f), y, r*std::sin(f))*R; out = std::max(out, std::fabs(length(uneven(b, Vec3(q.x*s, q.y, q.z)) - uneven(b, Vec3(c.x*s, c.y, c.z))) - R)); }
        printf("ball out of round by %.3f mm\n", out*1000); return bad != 0; }
    if (moves) {                                             // do face::moveOf's numbers shut the eye without entering the ball, and part the lips?
        const face::Eye& E = form.eye; float in = 1, most = 0; Vec3 where; int n = 0, bad = 0; auto rise = [&](const Vec3& d) { return 1.04f*face::mm*saturate(1 - 2*(1 - d.z)/.24f); }; for (const Part& p : b.parts) if (p.side == 1 && (p.name == "upper_lid" || p.name == "lower_lid")) { TriMesh m; surfaceNets(p.f, p.lo, p.hi, .0007f, m);
            for (auto& q : m.v) { const float was = E.ball(q.p); for (float t : { .25f, .5f, .75f, 1.f }) { const Vec3 d = face::moveOf(form, q.p).toShut, a = q.p - E.c, c = a + d; const Vec3 r = E.c + normalizeSafe(lerp(normalizeSafe(a, a), normalizeSafe(c, a), t), a)*(lerpf(length(a) - rise(normalizeSafe(a, a)), length(c) - rise(normalizeSafe(c, a)), t)); const Vec3 r1 = r + normalizeSafe(r - E.c, a)*rise(normalizeSafe(r - E.c, a));      // as the shader goes there
                const float g = E.ball(r1) - std::min(was, .1e-3f); if (g < in) in = g, where = (q.p - E.c)*1000.f; ++n; } } }
        float gap = 0; for (size_t i = 3; i + 3 < E.upper.size(); ++i) { const Vec3 a = E.upper[i], c = E.lower[i]; gap = std::max(gap, std::fabs((a + face::moveOf(form, a + Vec3(0,.02e-3f,0)).toShut).y - (c + face::moveOf(form, c - Vec3(0,.02e-3f,0)).toShut).y)); most = std::max(most, length(face::moveOf(form, a + Vec3(0,.02e-3f,0)).toShut)); }
        bad += in < -.05e-3f; bad += gap > .2e-3f; printf("[%s] blink: edges meet within %.2f mm, way of the upper edge %.1f mm, deepest into the ball %.3f mm (at %.1f %.1f %.1f from its middle), %d places\n", bad ? "FAIL" : " ok ", gap*1000, most*1000, std::min(0.f, in)*1000, where.x, where.y, where.z, n);
        const face::Mouth& M = form.mouth; float hi = 0, lo = 1; for (float x = 0; x < M.ch.x*.85f; x += .001f) { const Vec3 q(x, M.slitY(x), M.sagZ(x)); hi = std::max(hi, face::moveOf(form, q + Vec3(0,.0005f,0)).jaw); lo = std::min(lo, face::moveOf(form, q - Vec3(0,.0005f,0)).jaw); }
        const bool ok = hi < .01f && lo > .99f; printf("[%s] mouth: the upper lip takes %.2f of the jaw, the lower %.2f; corner %.2f, chin %.2f\n", ok ? " ok " : "FAIL", hi, lo, face::moveOf(form, M.ch + Vec3(.004f,0,0)).jaw, face::moveOf(form, b.at("chin") + Vec3(0,.01f,.01f)).jaw); return bad || !ok; }
    std::unique_ptr<skin::Flesh> fl; if (fat) { trunk::bones(b); arm::bones(b); leg::bones(b); trunk::muscles(b); arm::muscles(b); leg::muscles(b); if (!pose.empty()) { std::string key = "build/forge/face_mesh"; for (int i = 2; i < argc; ++i) { const std::string a = argv[i]; if (a == "-pose" || a == "-size") { ++i; continue; } if (a != "-close" && a != "-fresh") key += "_" + a; } key += ".bin"; HeadMesh g; if (fresh || !g.file(key, false)) { skin::Flesh whole(b); const skin::GameMesh m = skin::wear(whole); g.p = m.p; g.n = m.n; g.ix = m.tris(0); g.chart = m.chart[0]; g.file(key, true); } printf("mesh after %.0f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); return drawPoses(b, g, pose, close, size, argv[1]); } skin::Sources s; s.dresses = true; s.carve = [](const Body&, const Vec3&, float d) { return d; }; fl.reset(new skin::Flesh(b, s)); }      // -skin: the skull, the muscles and the fat of anat-skin over them
    if (!fat) { head.bake(); if (real) head.flesh(b); } const Field skin = [&](const Vec3& p) { return form.dress(p, fat ? (*fl)(p) : head(p)); };
    if (sizes) {                                             // depth of the skin with and without the face, and the angles and gaps a face is measured by
        const Field bare = [&](const Vec3& p) { return fat ? (*fl)(p) : head(p); }; auto front = [&](const Field& f, float x, float y) { for (float z = .15f; z > .02f; ) { const float d = f(Vec3(x, y, z)); if (d < 2e-5f) return z; z -= std::max(2e-5f, d*.6f); } return 0.f; };
        const Vec3 n = b.at("nose_root"), t = b.at("pronasale"), s = b.at("subnasale"), st = b.at("stomion"), e = b.at("eye"), al = b.at("alare"), ch = b.at("cheilion"); const float lowest = b.at("chin").y;
        printf("z in mm, head / with the face\n   y       x=0          x=12         x=20         x=30         x=40\n"); for (float y = n.y + .024f; y > lowest; y -= .004f) { printf("%6.1f", y*1000); for (float x : { 0.f, .012f, .020f, .030f, .040f }) printf("  %5.1f/%5.1f", front(bare, x, y)*1000, front(skin, x, y)*1000); printf("\n"); }
        auto z = [&](float y) { return front(skin, 0, y); }; auto P = [&](float y) { return Vec3(0, y, z(y)); }; auto angle = [](const Vec3& a, const Vec3& c, const Vec3& d) { return std::acos(clampf(dot(normalize(a-c), normalize(d-c)), -1, 1))*180/kPi; };
        auto far_ = [&](float a, float c, float sgn) { float best = a; for (float y = a; y < c; y += .0005f) if (sgn*z(y) > sgn*z(best)) best = y; return best; };
        const float yn = far_(n.y - .010f, n.y + .012f, -1), yt = far_(t.y - .008f, t.y + .008f, 1), yc = far_(lowest, lowest + .030f, 1), yu = far_(st.y + .001f, st.y + .012f, 1), yl = far_(st.y - .013f, st.y - .001f, 1); float ys = s.y, sharp = 180; for (float y = s.y - .006f; y < s.y + .005f; y += .0005f) if (z(y) < z(yt) - .008f) { const float a = angle(P(y + .003f), P(y), P(y - .003f)); if (a < sharp && z(y + .003f) > z(y)) sharp = a, ys = y; }
        const Vec3 N = P(yn), T = P(yt), S = P(ys), U = P(yu), L = P(yl), C = P(yc), mid = P(lerpf(yn, yt, .55f)); auto eline = [&](const Vec3& q) { const Vec3 d = normalize(C - T), r = q - T; return (r.y*d.z - r.z*d.y)*-1000; };
        printf("nose: length %.1f, stands out %.1f (%.2f of its length), angle to the brow %.0f, to the lip %.0f, tip %.0f, wings %.1f, inner corners of the eyes %.1f apart\n", length(T-N)*1000, (T.z-S.z)*1000, (T.z-S.z)/length(T-N), angle(P(yn + .018f), N, mid), angle(P(ys + .0025f), S, U), angle(mid, T, P(ys + .002f)), al.x*2000, b.at("endocanthion").x*2000);
        printf("lips: philtrum %.1f, red %.1f and %.1f, mouth %.1f wide, behind the line from tip to chin %.1f and %.1f\n", (S.y - form.mouth.bow[0].y)*1000, (form.mouth.bow[0].y - st.y)*1000, (st.y - form.mouth.under[0].y)*1000, ch.x*2000, eline(U), eline(L));
        const auto& up = form.eye.upper; const auto& lo = form.eye.lower; float hi = 0, low = 0, h = 0; for (size_t i = 0; i + 1 < up.size(); ++i) { if (up[i].x <= e.x && up[i+1].x > e.x) hi = up[i].y, low = lo[i].y; h = std::max(h, up[i].y - lo[i].y); }
        const float cornea = e.z + .0128f; printf("eye: %.1f wide, %.1f high, upper lid %.1f over the iris, lower %.1f; cornea %.1f before the outer rim of bone, %.1f behind the brow, %.1f before the cheek\n", (form.eye.ex.x - form.eye.en.x)*1000, h*1000, (e.y + form.eye.limbus - hi)*1000, (low - e.y + form.eye.limbus)*1000, (cornea - b.at("orbit_out").z)*1000, (front(skin, e.x, e.y + .020f) - cornea)*1000, (cornea - front(skin, e.x, e.y - .022f))*1000);
        printf("ear, rim to head:"); for (float v : { 25.f, 12.f, 0.f, -14.f }) { const Vec3 k = form.ear.at(-21, v, 0); float out = 0, wall = 0; for (float x = .12f; x > .03f; x -= .0002f) { const Vec3 q(x, k.y, k.z); if (!out && skin(q) < 0) out = x; if (!wall && bare(q) < 0) wall = x; } printf(" %.1f", (out - wall)*1000); } printf(" mm\n"); return 0; }
    OldSkin old; if (!oldWho.empty() && !old.load(b, oldWho)) return 1;      // -old man|woman: the colour map of a present person over it
    std::vector<const Part*> eyes, hard; for (const Part& p : b.parts) if (p.side != 0) { if (p.name == "eyeball" || p.name == "caruncle" || p.name == "tear_line") eyes.push_back(&p); else if (p.layer == Layer::Tooth) hard.push_back(&p); }
    std::vector<const Part*> all; for (const Part& p : b.parts) if (only.empty() || ("," + only + ",").find("," + p.name + ",") != std::string::npos) all.push_back(&p);
    const Vec3 e = b.at("eye"), t = b.at("pronasale"), m = b.at("stomion"), a = b.at("tragion");
    std::vector<Shot> shots; auto put = [&](const char* set_, std::vector<Shot> s) { if (want == set_ || want == "all") for (auto& q : s) shots.push_back(q); };
    put("head", { {"front",0,0,{0,1.690f,0},.27f}, {"three quarters",.75f,.05f,{0,1.690f,0},.27f}, {"side",1.5708f,0,{0,1.690f,0},.27f} });
    put("socket", { {"socket front",0,0,Vec3(.02f,1.672f,.08f),.13f}, {"socket 3/4",.75f,.0f,Vec3(.025f,1.672f,.07f),.13f}, {"low front",0,-.05f,Vec3(0,1.610f,.05f),.15f}, {"low side",1.5708f,0,Vec3(0,1.600f,.03f),.17f} });
    put("eye", { {"eye front",0,0,e,.058f}, {"eye 3/4",.7f,.05f,e,.058f}, {"eye side",1.45f,0,e,.058f} });
    put("nose", { {"nose front",0,0,t,.07f}, {"nose 3/4",.75f,0,t,.07f}, {"nose side",1.5708f,0,t,.07f}, {"nose below",.0f,-.75f,t,.07f} });
    put("mouth", { {"mouth front",0,0,m,.075f}, {"mouth 3/4",.75f,0,m,.075f}, {"mouth side",1.5708f,0,m,.075f} });
    put("teeth", { {"teeth front",0,0,m + Vec3(0,0,-.02f),.085f}, {"teeth 3/4",.75f,.1f,m + Vec3(0,0,-.02f),.085f}, {"teeth from below",0,-1.2f,m + Vec3(0,0,-.03f),.085f} });
    put("ear", { {"ear side",1.5708f,0,a,.085f}, {"ear 3/4",.9f,0,a,.085f}, {"ear front",.1f,0,a,.085f}, {"ear zoom",1.3f,0,a,.03f}, {"ear back",2.6f,0,a,.085f} });
    if (parts) for (Shot& s : shots) if (s.span > .2f) { s.at = Vec3(0,1.655f,.04f); s.span = .16f; }
    const int cols = want == "all" ? 4 : (int)shots.size(), rows = ((int)shots.size() + cols - 1)/cols; Image im(cols*size, rows*size, 3, 60);
    auto away = [](const Part& p, const Vec3& q) { return length(maxV(maxV(p.lo-q, q-p.hi), Vec3(0,0,0))); };
    auto nearest = [&](const std::vector<const Part*>& s, const Vec3& q, const Part** who) { float d = 1; for (const Part* p : s) { const float f = away(*p, q); if (f >= d) continue; const float v = f > .002f ? f : p->f(q); if (v < d) { d = v; *who = p; } } return d; };
    auto scene = [&](const Vec3& w, const Part** who) { const Vec3 p = crooked ? w*2.f - uneven(b, w) : w; *who = nullptr; if (parts) return nearest(all, p, who); float d = skin(p); const Vec3 q = face::mir(p); const Part* k = nullptr; const float x = std::min(nearest(eyes, q, &k), p.z > 0 ? nearest(hard, q, &k) : 1.f); if (x < d) { d = x; *who = k; } return d; };
    auto march = [&](Vec3 o, const Vec3& d, float far_, float* at, const Part** who) { float s = 0; for (int i = 0; i < 420 && s < far_; ++i) { const float v = scene(o + d*s, who); if (v < 4e-5f) { *at = s; return true; } s += clampf(v*.72f, 3e-5f, .0035f); } return false; };
    std::atomic<int> next{0}; auto work = [&] { for (int y; (y = next++) < im.h; ) for (int x = 0; x < im.w; ++x) {
        const size_t k = (size_t)(y/size*cols + x/size); if (k >= shots.size()) continue; const Shot& s = shots[k];
        const Vec3 look(-std::sin(s.yaw)*std::cos(s.pitch), -std::sin(s.pitch), -std::cos(s.yaw)*std::cos(s.pitch)), right(std::cos(s.yaw), 0, -std::sin(s.yaw)), up = cross(right, look); const float D = 1.1f;
        const float px = ((x%size + .5f)/size - .5f)*s.span, py = (.5f - (y%size + .5f)/size)*s.span; const Vec3 eye = s.at - look*D, dir = normalize(look*D + right*px + up*py);
        // enter the sphere round the head
        const Vec3 c = eye - Vec3(0,1.65f,0); const float B = dot(c, dir), C = dot(c,c) - .19f*.19f, disc = B*B - C; Vec3 col(.23f,.24f,.26f); float at; const Part* who;
        if (disc > 0) { const Vec3 o = eye + dir*std::max(0.f, -B - std::sqrt(disc)); if (march(o, dir, 2*std::sqrt(disc), &at, &who)) {
            const Vec3 p = o + dir*at; auto f = [&](const Vec3& q) { const Part* z; return scene(q, &z); }; const float h = 1.5e-4f; Vec3 n = normalize(Vec3(f(p+Vec3(h,0,0)) - f(p-Vec3(h,0,0)), f(p+Vec3(0,h,0)) - f(p-Vec3(0,h,0)), f(p+Vec3(0,0,h)) - f(p-Vec3(0,0,h))));
            Vec3 base(.66f,.46f,.37f); float gloss = .10f, sharp = 18; const Vec3 q = face::mir(p);
            if (!who) base = lerp(base, Vec3(.60f,.27f,.25f), form.mouth.red(p)), base = std::fabs(q.y - e.y) < .02f && q.z > e.z && form.eye.ap(q.x, q.y) < 1e-4f ? Vec3(.66f,.36f,.32f) : base;
            if (!who && !oldWho.empty()) { Vec3 k; if (old.colour(crooked ? p*2.f - uneven(b, p) : p, k)) base = Vec3(std::pow(k.x,2.2f), std::pow(k.y,2.2f), std::pow(k.z,2.2f)), gloss = .03f; }
            if (!who) {} else if (who->name == "eyeball") { const float r = std::sqrt(sq(q.x-e.x) + sq(q.y-e.y)); base = q.z < e.z ? Vec3(.8f,.76f,.73f) : r > 5.9e-3f ? Vec3(.82f,.79f,.76f) : r > 5.3e-3f ? Vec3(.16f,.12f,.10f) : r > 1.9e-3f ? Vec3(.26f,.17f,.10f) : Vec3(.015f,.015f,.015f); gloss = .9f; sharp = 300; }
            else if (who->name == "caruncle") { base = Vec3(.72f,.36f,.33f); gloss = .4f; sharp = 60; } else if (who->name == "tear_line") { base = Vec3(.74f,.55f,.50f); gloss = .8f; sharp = 200; }
            else if (who->name.rfind("gum", 0) == 0 || who->name == "tongue") base = Vec3(.62f,.26f,.25f); else if (who->layer == Layer::Tooth) { base = Vec3(.80f,.76f,.66f); gloss = .4f; sharp = 60; }
            else if (who->layer == Layer::Cartilage) base = Vec3(.55f,.68f,.72f); else if (who->layer == Layer::Fat) base = Vec3(.80f,.66f,.30f); else if (who->name == "iris") base = Vec3(.26f,.17f,.10f);
            const Vec3 key = normalize(right*-.55f + up*.65f - look*.75f), fill = normalize(right*.9f + up*.1f - look*.5f), H = normalize(key - dir);
            float sh; const Part* z; const bool dark = march(p + n*6e-4f, key, .12f, &sh, &z); float ao = 1; for (int i = 1; i <= 4; ++i) { const float r = .0011f*i*i; ao -= saturate((r - (who ? f(p + n*r) : skin(p + n*r)))/r)*.20f; } ao = std::max(.12f, ao);
            const float lit = std::max(0.f, (dot(n,key)+.15f)/1.15f)*(dark ? .12f : 1.f); col = base*(lit*.95f + std::max(0.f, dot(n,fill))*.16f*ao + (.22f + .10f*dot(n,up))*ao); if (!dark) { const float g = gloss*std::pow(std::max(0.f, dot(n,H)), sharp); col += Vec3(g,g,g); }
        } }
        uint8_t* o = im.at(x, y); o[0] = (uint8_t)(255*std::pow(saturate(col.x), 1/2.2f)); o[1] = (uint8_t)(255*std::pow(saturate(col.y), 1/2.2f)); o[2] = (uint8_t)(255*std::pow(saturate(col.z), 1/2.2f)); } };
    std::vector<std::thread> ts; for (int i = 0; i < 10; ++i) ts.emplace_back(work); for (auto& q : ts) q.join();
    const uint8_t white[3] = {230,230,230}; for (size_t i = 0; i < shots.size(); ++i) label(im, shots[i].name, (int)(i%cols)*size + 8, (int)(i/cols)*size + 8, 2, white);
    writePng(argv[1], im); printf("%s: %zu shots, %.1f s\n", argv[1], shots.size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); return 0;
}
