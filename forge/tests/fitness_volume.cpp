// fitness_volume.cpp - does the finished body hold the kilograms the rules of the game give it?
// Measures the skin mesh the game wears (forge/lib/anatomy/person.h, level 0, the bind pose) and compares its volume with
// massOf() of src/game/Fitness.h for the same person: PLAN.md section 9 wants them within 5%.
// A body is not one material: fat weighs .9007 kg a litre and all the rest 1.100 (Siri 1961), and a body
// with air in its chest is larger than its flesh. The air: what is left in the lungs after a quiet breath.
// Build: forge\build.bat libs, then tools\anatomy\fitness_volume.bat (builds and runs)
//   fitness_volume                 the eight figures, both sexes, and four seeds
//   fitness_volume -grid           muscle 0 .. 2 against fat 0 .. 2, for tuning
//   fitness_volume -figure 5 [-f]  one of them
#include "../lib/anatomy/person.h"
#include "../../src/game/Fitness.h"
#include <mutex>
using namespace anat;

struct One { std::string name; Who w; double litres = 0, zone[3] = {}, kg = 0, lean = 0, fat = 0, want = 0, seconds = 0, bmi = 0; };

static double volumeOf(const std::vector<Vec3>& p, const std::vector<uint32_t>& ix) {
    double s = 0; const Vec3 o(0, .95f, 0);
    for (size_t k = 0; k + 2 < ix.size(); k += 3) s += (double)dot(p[ix[k]]-o, cross(p[ix[k+1]]-o, p[ix[k+2]]-o));
    return s/6;
}
static void measure(One& o) {
    const double t0 = forge::now(); const Body b = person(o.w);
    skin::Sources src; src.dresses = true; src.carve = [](const Body& q, const Vec3& p, float d) { return face::formOf(q)->dress(p, d); };
    skin::Flesh f(b, src); const skin::GameMesh g = skin::wear(f);
    o.litres = volumeOf(g.open, g.tris(0))*1000;
    BodySpec s; s.age = o.w.age; s.height = b.rig.height > 0 ? b.rig.height : kRefHeight; s.female = o.w.female ? 1.f : 0.f;
    const FitBody k = fitFromShape(s, o.w.shape);
    o.kg = massOf(k); o.fat = k.fat; o.lean = leanOf(k); o.bmi = o.kg/sq((double)s.height);
    const double air = (o.w.female ? 2.4 : 3.0) + .1;    // litres: lungs at rest, gas in the gut
    o.want = o.fat/.9007 + o.lean/1.100 + air; o.seconds = forge::now()-t0;
}
int main(int argc, char** argv) {
    bool grid = false; int figure = -1, sex = -1;
    for (int i = 1; i < argc; ++i) { if (!strcmp(argv[i], "-grid")) grid = true; else if (!strcmp(argv[i], "-f")) sex = 1; else if (!strcmp(argv[i], "-m")) sex = 0; else if (!strcmp(argv[i], "-figure") && i+1 < argc) figure = atoi(argv[++i]); else { printf("what is '%s'?\n", argv[i]); return 2; } }
    static const char* names[] = { "ordinary", "thin", "runner", "athlete", "bodybuilder", "strongman", "stout", "obese" };
    std::vector<One> all;
    for (int f = 0; f < 2; ++f) { if (sex >= 0 && f != sex) continue; const char* who = f ? "woman" : "man";
        if (grid) { for (float m : { 0.f, .5f, 1.f, 2.f }) for (float a : { 0.f, .3f, 1.f, 2.f }) { One o; o.w.female = f; o.w.shape.setMuscle(m); o.w.shape.fat = a; char t[64]; snprintf(t, sizeof t, "%s m %.1f f %.1f", who, m, a); o.name = t; all.push_back(o); } continue; }
        for (int k = 0; k < (int)Figure::Count; ++k) { if (figure >= 0 && k != figure) continue; One o; o.w.female = f; o.w.shape = figureShape((Figure)k); o.name = std::string(who) + " " + names[k]; all.push_back(o); }
        if (figure < 0) { for (uint32_t s : { 3u, 5u }) { One o; o.w = personWho(s, f); o.name = std::string(who) + " seed " + std::to_string(s); all.push_back(o); } One o; o.w.female = f; o.w.age = 75; o.name = std::string(who) + " of 75"; all.push_back(o); } }
    std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (int t = 0; t < 2; ++t) crew.emplace_back([&] { for (size_t i; (i = next++) < all.size(); ) measure(all[i]); });
    for (auto& t : crew) t.join();
    int bad = 0; printf("%-20s %7s %6s %6s | %8s %8s %7s\n", "", "kg", "index", "fat", "mesh, l", "wanted", "off");
    for (const One& o : all) { const double e = o.litres/o.want - 1; const bool fine = std::fabs(e) <= .05; bad += !fine; printf("%-20s %7.1f %6.1f %5.1f%% | %8.1f %8.1f %+6.1f%% %s (%.0f s)\n", o.name.c_str(), o.kg, o.bmi, 100*o.fat/o.kg, o.litres, o.want, 100*e, fine ? "ok" : "FAIL", o.seconds); }
    printf("%d of %zu off by more than 5%%\n", bad, all.size()); return bad ? 1 : 0;
}
