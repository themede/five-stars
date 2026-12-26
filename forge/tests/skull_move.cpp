// skull_move.cpp - the jaw, the throat and the pulls of the face: do bones stay out of each other, does the skin fold, are the measures those of people?
//   forge_test_skull_move [seeds]        each seed as a man and a woman; exit 1 on a fault. Owner: anat-skull.
#include "../lib/anatomy/person.h"
#include <chrono>
#include <cstdio>
using namespace anat;
static int bad = 0;
static void fail(const char* who, const char* what, double v, const char* at = "") { ++bad; printf("[FAIL] %s: %s %.2f %s\n", who, what, v, at); }
// share of the surface of a that lies deeper than `deep` in b
static double inside(const Part& a, const Part& b, float deep, float* most = nullptr) {
    TriMesh m; surfaceNets(a.f, a.lo, a.hi, .003f, m); int in = 0; float d = 0; for (const FV& q : m.v) { const float x = b.f(q.p); if (x < -deep) ++in; d = std::min(d, x); } if (most) *most = -d*1000; return m.v.empty() ? 1 : (double)in/m.v.size(); }
static const Part& part(const Body& b, const char* n, int side = 1) { for (const Part& p : b.parts) if (p.name == n && p.side != 1 - side) return p; throw std::runtime_error(n); }
int main(int c, char** v) {
    const int seeds = c > 1 ? atoi(v[1]) : 4; printf("person        opening  turn  slide  joint in  crown of jaw  worst squeeze of skin\n");
    for (int s = 0; s < seeds; ++s) for (int f = 0; f < 2; ++f) {
        Who w = personWho((uint32_t)s, f != 0); if (s == 3) w.age = 80; if (s == 2) w.shape = figureShape(Figure::Bodybuilder); if (s && s <= 4) skull::descend(w.v, (skull::Descent)s);
        const Body rest = person(w, kSkull); char who[40]; snprintf(who, 40, "seed %d %s", s, f ? "woman" : "man"); double wide = 0, turn = 0, slide = 0, joint = 0; float deep = 0; double worst = 1; std::string at; float poke = 8; char pokeAt[60] = "";
        for (int k = 0; k < 4 + (int)skull::Mood::Count; ++k) {
            skull::Motion m; if (k < 4) { m.jaw = k == 3 ? 0 : k*.5f; m.swallow = k == 3; } else m = skull::moodOf((skull::Mood)(k-4));
            Body b = rest; const skull::Mover M(rest, m); if (k != 4 || s == 0) skull::pose(b, m); if (b.parts.size() != rest.parts.size()) fail(who, "parts lost", (double)b.parts.size());
            for (const Part& p : b.parts) { const float d = p.f((p.lo + p.hi)*.5f); if (!(std::fabs(d) < 10)) fail(who, "not a number in", 0, p.name.c_str()); if (p.side == 0) continue;
                float edge = 1; const Vec3 e = p.hi - p.lo; for (int i = 0; i < 6; ++i) for (int q = 0; q < 400; ++q) { float u[3]; int ax = i/2; u[ax] = (float)(i&1); u[(ax+1)%3] = (q%20)/19.f; u[(ax+2)%3] = (q/20)/19.f; edge = std::min(edge, p.f(p.lo + Vec3(e.x*u[0], e.y*u[1], e.z*u[2]))); }
                if (edge < -.0008f && p.layer != Layer::Fat && !(p.side < 0 && p.lo.x > -.001f)) fail(who, "sticks out of its box, mm", -edge*1000, p.name.c_str()); }
            if (k == 2) { wide = 1000*(length(b.at("infradentale") - b.at("prosthion")) - length(rest.at("infradentale") - rest.at("prosthion"))); turn = M.angle*180/kPi; slide = 1000*length(M.slide);
                const double a = inside(part(b,"mandible"), part(b,"cranium"), .0015f, &deep); joint = a*100; if (a > .012) fail(who, "of the open jaw lies in the skull, %", a*100); float z = 0; const double y = inside(part(b,"mandible"), part(b,"zygomatic"), .001f, &z); if (y > .01) fail(who, "of the open jaw lies in the cheekbone, %", y*100);
                if (std::fabs(wide - 1000*skull::Mover::widest(w)) > .5) fail(who, "opening is not what was asked, mm", wide); if (turn < 24 || turn > 38) fail(who, "turn of the jaw, degrees (people 32 to 34)", turn); }
            // the skin: a small cube at each place must not turn inside out or be pressed flat
            for (const char* n : { "cranium", "mandible" }) { TriMesh t; const Part& p = part(rest, n); surfaceNets(p.f, p.lo, p.hi, .006f, t); for (const FV& q0 : t.v) { const Vec3 q = q0.p + q0.n*.008f; if (q.z < 0 || (std::fabs(q.y - M.slit) < .008f && std::fabs(q.x) < M.corner.x*1.1f)) continue; const float h = 4e-4f; auto G = [&](Vec3 x) { return M.onSkin(x); };
                const Vec3 a = (G(q+Vec3(h,0,0)) - G(q-Vec3(h,0,0)))*(.5f/h), e = (G(q+Vec3(0,h,0)) - G(q-Vec3(0,h,0)))*(.5f/h), g = (G(q+Vec3(0,0,h)) - G(q-Vec3(0,0,h)))*(.5f/h); const double J = dot(a, cross(e, g)); if (k < 3 && p.name == "mandible" && q0.p.y < M.pivot.y - .03f && q0.n.x*q0.p.x >= 0 && (std::fabs(q0.n.x) > .5f || q0.n.y < -.5f)) { const float d = part(b,"mandible").f(G(q))*1000; if (d < poke) { poke = d; snprintf(pokeAt, 60, "at %.0f %.0f %.0f", q.x*1000, q.y*1000, q.z*1000); } } if (J < worst) { worst = J; char s2[90]; snprintf(s2, 90, "motion %d at %.0f %.0f %.0f", k, q.x*1000, q.y*1000, q.z*1000); at = s2; } } }
        }
        if (worst < .08) fail(who, "skin folds, volume left", worst, at.c_str());
        if (poke < 1.f) fail(who, "the open jaw comes through skin 8 mm thick, left mm", poke, pokeAt);
        printf("%-12s %5.1f mm %5.1f %6.1f %6.2f%% %8.1f mm %10.2f  %s; skin over the jaw %.1f %s\n", who, wide, turn, slide, joint, deep, worst, at.c_str(), poke, pokeAt);
    }
    { Who w; const Body b = person(w, kSkull); const skull::Mover M(b, skull::moodOf(skull::Mood::Fear)); auto t = std::chrono::steady_clock::now(); Vec3 s(0,0,0); for (int i = 0; i < 200000; ++i) { const Vec3 q((i%97)*.0008f-.04f, 1.56f+(i%211)*.001f, .08f); s += M.onSkin(q); } printf("one vertex %.2f us (%g)\n", std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()*5, s.x); 
      // shut again is as it was, wrong input does no harm
      skull::Motion m; m.jaw = 7; m.swallow = -3; m.pull[skull::kSmile] = 40; const skull::Mover W(b, m); if (std::fabs(W.angle*180/kPi - 31) > 9 || length(W.pulled(b.at("pull_zygomaticus_major_to"))) > .02f) fail("bad input", "not held", W.angle); const skull::Mover Z(b, skull::Motion()); const Vec3 q(.02f,1.6f,.09f); if (length(Z(q, 1) - q) > 0) fail("rest", "moves", 0); }
    printf("%d failed\n", bad); return bad ? 1 : 0;
}
