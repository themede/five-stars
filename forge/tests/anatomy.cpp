// anatomy.cpp - is the person made of forge/lib/anatomy put together like one?
// Build and run: tools\anatomy\test.bat [skull|trunk|arm|leg|face] [-f] [-seed N] [-figure 1..7] [-tense] [-age 18..90]   (another person: personWho; a figure: BodyShape.h)
// For every part: it exists, its box holds it, bones touch their neighbours, a
// muscle reaches from one bone to another and does not run through a bone.
// The names below ARE the task of each session: a missing one is a failure.
#include <atomic>
#include <cstring>
#include <set>
#include <thread>
#include "../lib/anatomy/person.h"
using namespace anat;

static std::vector<std::string> words(const char* s) { std::vector<std::string> o; std::string w; for (; ; ++s) { if (*s == ' ' || !*s) { if (!w.empty()) o.push_back(w); w.clear(); if (!*s) return o; } else w += *s; } }
static std::vector<std::string> wanted(int region) {
    std::vector<std::string> o; auto add = [&](const char* s) { for (auto& w : words(s)) o.push_back(w); };
    auto row = [&](const char* s, int a, int b) { for (int i = a; i <= b; ++i) o.push_back(s + std::to_string(i)); };
    if (region == kSkull) { add("cranium zygomatic maxilla nasal_bone mandible hyoid_bone thyroid_cartilage"); row("vertebra_c", 1, 7);
        add("temporalis masseter frontalis corrugator orbicularis_oculi nasalis levator_labii zygomaticus_minor zygomaticus_major orbicularis_oris buccinator depressor_anguli depressor_labii mentalis digastric sternohyoid sternocleidomastoid scalenes splenius platysma"); }
    if (region == kTrunk) { row("vertebra_t", 1, 12); row("vertebra_l", 1, 5); row("rib_", 1, 12); row("costal_cartilage_", 1, 10); add("sternum sacrum_bone coccyx_bone hip_bone");
        add("trapezius latissimus erector_spinae rhomboids pectoralis_major pectoralis_minor serratus_anterior intercostals rectus_abdominis external_oblique internal_oblique transversus quadratus_lumborum iliopsoas gluteus_maximus gluteus_medius tensor_fasciae_latae"); }
    if (region == kArm) { add("clavicle scapula humerus radius ulna"); row("carpal_", 1, 8); row("metacarpal_", 1, 5); row("phalanx_1_", 1, 2); for (int f = 2; f <= 5; ++f) row(("phalanx_" + std::to_string(f) + "_").c_str(), 1, 3);
        add("deltoid supraspinatus infraspinatus teres_major teres_minor subscapularis coracobrachialis biceps brachialis triceps brachioradialis pronator_teres flexor_carpi_radialis palmaris_longus flexor_carpi_ulnaris flexor_digitorum extensor_carpi_radialis extensor_digitorum extensor_carpi_ulnaris thumb_extensors thenar hypothenar interossei"); }
    if (region == kLeg) { add("femur patella_bone tibia fibula talus calcaneus navicular cuboid"); row("cuneiform_", 1, 3); row("metatarsal_", 1, 5); row("toe_1_", 1, 2); for (int f = 2; f <= 5; ++f) row(("toe_" + std::to_string(f) + "_").c_str(), 1, 3);
        add("rectus_femoris vastus_lateralis vastus_medialis vastus_intermedius sartorius gracilis adductors biceps_femoris semitendinosus semimembranosus patellar_ligament gastrocnemius soleus achilles tibialis_anterior extensor_digitorum_longus peroneus tibialis_posterior foot_sole extensor_brevis"); }
    if (region == kFace) add("eyeball upper_lid lower_lid nose_septum nose_tip nose_wing upper_lip lower_lip ear teeth_upper teeth_lower tongue cheek_fat eye_fat");
    return o;
}
// muscles that end in the skin or in each other, not on two bones
static bool softEnds(const std::string& n) { static const auto w = words("frontalis corrugator orbicularis_oculi nasalis levator_labii zygomaticus_minor zygomaticus_major orbicularis_oris buccinator depressor_anguli depressor_labii mentalis platysma interossei thenar hypothenar foot_sole"); return std::find(w.begin(), w.end(), n) != w.end(); }

int main(int argc, char** argv) {
    int region = kAll, seed = 0, figure = 0, age = 0; bool tense = false; bool female = false; const char* names[] = { "all", "skull", "trunk", "arm", "leg", "face" };
    for (int i = 1; i < argc; ++i) { bool known = false; if (!strcmp(argv[i], "-f")) { female = known = true; } if (!strcmp(argv[i], "-age") && i + 1 < argc) { age = std::max(18, atoi(argv[++i])); continue; } if (!strcmp(argv[i], "-tense")) { tense = known = true; } if (!strcmp(argv[i], "-seed") && i + 1 < argc) { seed = atoi(argv[++i]); continue; } if (!strcmp(argv[i], "-figure") && i + 1 < argc) { figure = (int)clampf((float)atoi(argv[++i]), 0, (float)Figure::Count - 1); continue; } for (int r = 0; r < 6; ++r) if (!strcmp(argv[i], names[r])) { region = r; known = true; } if (!known) { printf("what is '%s'?\n", argv[i]); return 1; } }
    Who who = personWho((uint32_t)seed, female); if (figure) who.shape = figureShape((Figure)figure);
    if (age) who.age = (float)age;
    if (tense) for (float& t : who.tense) t = 1;
    const Body b = person(who);                                // always the whole body: neighbours matter
    int fails = 0, warned = 0; std::set<std::string> have, mine; for (const Part& p : b.parts) have.insert(p.name);
    for (int r = 1; r <= 5; ++r) if (!region || r == region) { int miss = 0; std::string l; for (auto& n : wanted(r)) { mine.insert(n); if (!have.count(n)) { ++miss; l += " " + n; } } printf("[%s] %-5s %zu parts wanted, %d missing%s\n", miss ? "FAIL" : " ok ", names[r], wanted(r).size(), miss, l.c_str()); fails += miss; }
    { std::map<std::string,int> seen; for (const Part& p : b.parts) if (++seen[p.name + (char)('1' + p.side)] == 2) { printf("[FAIL] %s is there twice\n", p.name.c_str()); ++fails; } }

    std::vector<std::string> say(b.parts.size()); std::vector<double> vol(b.parts.size()); std::atomic<size_t> next{0}; std::atomic<int> bad{0};
    auto hard = [](const Part& p) { return p.layer == Layer::Bone || p.layer == Layer::Cartilage || p.layer == Layer::Tendon; };
    auto work = [&] { for (size_t i; (i = next++) < b.parts.size(); ) {
        const Part& p = b.parts[i]; if (p.side == 0) continue;                           // the left one is the mirror image
        if (region && !mine.count(p.name)) continue;
        auto fail = [&](const std::string& s) { say[i] += "[FAIL] " + p.name + ": " + s + "\n"; ++bad; };
        const Vec3 d = p.hi - p.lo; const float h = clampf(std::min(d.x, std::min(d.y, d.z))/10, .0008f, .004f);
        std::vector<Vec3> skin; size_t in = 0, face = 0; const int nx = (int)(d.x/h)+1, ny = (int)(d.y/h)+1, nz = (int)(d.z/h)+1;
        for (int z = 0; z <= nz; ++z) for (int y = 0; y <= ny; ++y) for (int x = 0; x <= nx; ++x) {
            const Vec3 q = p.lo + Vec3(d.x*x/nx, d.y*y/ny, d.z*z/nz); const float f = p.f(q); if (!(f == f)) { fail("not a number"); return; }
            if (f < 0) { ++in; if (!x || !y || !z || x == nx || y == ny || z == nz) ++face; } if (std::fabs(f) < h) skin.push_back(q); }
        vol[i] = in*(double)(d.x/nx)*(d.y/ny)*(d.z/nz); if (!in) { fail("empty"); continue; } if (face) fail("sticks out of its box");
        if (p.layer != Layer::Bone && p.layer != Layer::Muscle) continue;
        int touched = 0; float nearest = 1e9f; std::vector<char> deep(skin.size(), 0); std::string into; float worst = 0;
        for (const Part& q : b.parts) { if (&q == &p || !hard(q)) continue; if (q.name == "femur" && (p.name.rfind("phalanx_", 0) == 0 || p.name.rfind("metacarpal_", 0) == 0 || p.name.rfind("carpal_", 0) == 0)) continue; float m = 1e9f;      // the hands hang against the thighs in the pose of the rig only: skin.h builds with arms and legs spread
            for (size_t k = 0; k < skin.size(); ++k) { const Vec3& s = skin[k]; if (length(maxV(maxV(q.lo-s, s-q.hi), Vec3(0,0,0))) > .006f) continue; const float f = q.f(s); m = std::min(m, f); if (f < -.003f) { deep[k] = 1; if (f < worst) worst = f, into = q.name; } }
            nearest = std::min(nearest, m); if (m < .004f) ++touched; }
        char t[160]; const double run = skin.empty() ? 0 : 100.0*std::count(deep.begin(), deep.end(), 1)/skin.size();
        if (p.layer == Layer::Bone && nearest > .006f && p.name != "hyoid_bone") { snprintf(t, sizeof t, "floats, no other bone within 6 mm"); fail(t); }
        if (p.layer == Layer::Muscle && touched < (softEnds(p.name) ? 1 : 2)) { snprintf(t, sizeof t, "touches %d bones", touched); fail(t); }
        if (run > (p.layer == Layer::Muscle ? 12 : 8)) { snprintf(t, sizeof t, "%.0f%% of it runs deeper than 3 mm inside a bone, deepest %.1f mm in %s", run, -worst*1000, into.c_str()); fail(t); }
    } };
    std::vector<std::thread> ts; const int n = std::max(2, (int)std::thread::hardware_concurrency()/3); for (int i = 0; i < n; ++i) ts.emplace_back(work); for (auto& t : ts) t.join();
    double bone = 0, meat = 0; for (size_t i = 0; i < b.parts.size(); ++i) { if (!say[i].empty()) printf("%s", say[i].c_str()); const double v = vol[i]*(b.parts[i].side == 1 ? 2 : 1)*1000; if (b.parts[i].layer == Layer::Bone) bone += v; if (b.parts[i].layer == Layer::Muscle) meat += v; }
    fails += bad; (void)warned; printf("bones %.1f l, muscles %.1f l%s\n%d failed\n", bone, meat, region ? " (this region)" : "", fails); return fails ? 1 : 0;
}
