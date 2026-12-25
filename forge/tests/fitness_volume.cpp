// fitness_volume.cpp - does the finished body hold the kilograms the rules of the game give it, and where?
// Measures the skin mesh the game wears (forge/lib/anatomy/person.h, level 0, the open pose) against src/game/Fitness.h and
// BodyMass.h for the same person: the volume within 5% (PLAN.md section 9), the parts and the centre of mass (section 12, line 10).
// A body is not one material: fat weighs .9007 kg a litre and all the rest 1.100 (Siri 1961), and a body
// with air in its chest is larger than its flesh. The air: what is left in the lungs after a quiet breath.
// Build and run: forge\build.bat libs, then tools\anatomy\fitness_volume.bat [arguments]
//   -people | -grid | -ages        the eight figures of both sexes and four seeds | muscle against fat | 20, 45, 75, 90 years
//   -figure 5, -m, -f, -like "stout"   only some of them
//   -where                         also the middle of each part
//   -keep DIR                      made bodies are written there and read again next time: a minute each otherwise.
//                                  Empty the folder when forge/lib/anatomy changes.
#include "../lib/anatomy/person.h"
#include "../../src/game/BodyMass.h"
#include <mutex>
using namespace anat;

enum { cPelvis, cBelly, cChest, cHead, cUpper, cFore, cHand, cThigh, cShin, cFoot, kCuts };          // limbs: one side
static const char* const kCutName[kCuts] = { "pelvis", "belly", "chest", "head", "upperarm", "forearm", "hand", "thigh", "shin", "foot" };
struct One { std::string name; Who w; std::vector<Vec3> v; std::vector<uint32_t> ix; Vec3 S, H, elbow, wrist, knee, ankle;
    double rule[kCuts] = {}, ruleY = 0, ruleZ = 0, litres = 0, part[kCuts] = {}, y[kCuts] = {}, z[kCuts] = {}, kg = 0, lean = 0, fat = 0, want = 0, seconds = 0, bmi = 0, muscle = 0; };

static double volumeOf(const std::vector<Vec3>& p, const std::vector<uint32_t>& ix) {
    double s = 0; const Vec3 o(0, .95f, 0);
    for (size_t k = 0; k + 2 < ix.size(); k += 3) s += (double)dot(p[ix[k]]-o, cross(p[ix[k+1]]-o, p[ix[k+2]]-o));
    return s/6;
}
static bool file(One& o, const std::string& path, bool write) {
    FILE* f = fopen(path.c_str(), write ? "wb" : "rb"); if (!f) return false; bool ok = true;
    auto io = [&](void* p, size_t n) { ok = ok && (write ? fwrite(p, 1, n, f) : fread(p, 1, n, f)) == n; };
    uint32_t n[2] = { (uint32_t)o.v.size(), (uint32_t)o.ix.size() }; io(n, sizeof n); if (!write && ok) { o.v.resize(n[0]); o.ix.resize(n[1]); }
    io(o.v.data(), n[0]*sizeof(Vec3)); io(o.ix.data(), n[1]*4); for (Vec3* q : { &o.S, &o.H, &o.elbow, &o.wrist, &o.knee, &o.ankle }) io(q, sizeof(Vec3));
    fclose(f); return ok;
}
static void make(One& o) {
    const Body b = person(o.w); skin::Sources src; src.dresses = true; src.carve = [](const Body& q, const Vec3& p, float d) { return face::formOf(q)->dress(p, d); };
    skin::Flesh f(b, src); const skin::GameMesh g = skin::wear(f); o.v = g.open; o.v.resize(g.count[0]); o.ix = g.tris(0);
    o.S = f.open.S; o.H = f.open.H; o.elbow = f.open.armOut(b.at("j_elbow")); o.wrist = f.open.armOut(b.at("j_wrist")); o.knee = f.open.legOut(b.at("j_knee")); o.ankle = f.open.legOut(b.at("j_ankle"));
}
// Which part a point of the +X half belongs to. The planes: the seventh neck bone; the armpit and the top of the
// shoulder; from the crotch up and out through the front spine of the hip bone, 37 degrees from upright (Zatsiorsky); the joints of the limbs, across.
static int partAt(const One& o, const Vec3& p) {
    const auto past = [&](const Vec3& a, const Vec3& b, const Vec3& at) { return dot(p-at, normalize(b-a)) > 0; };
    if (p.y > 1.518f && p.x < .14f) return cHead;
    if (p.x > o.S.x-.025f && dot(p-o.S, Vec3(std::cos(.297f), std::sin(.297f), 0)) > -.025f) return past(o.elbow, o.wrist, o.wrist) ? cHand : past(o.S, o.elbow, o.elbow) ? cFore : cUpper;
    if (dot(p-o.H, Vec3(std::cos(37*kPi/180), -std::sin(37*kPi/180), 0)) > -.0186f) return past(o.knee, o.ankle, o.ankle) || p.y < .045f || (p.z > .05f && p.y < .12f) ? cFoot : past(o.H, o.knee, o.knee) ? cShin : cThigh;
    return p.y < 1.09f ? cPelvis : p.y < 1.24f ? cBelly : cChest;
}
static void cut(One& o) {                                  // columns through the body along z, 4 mm apart
    const float d = .004f, y0 = -.01f; const int W = 260, Hh = 460; std::vector<std::vector<std::pair<float,int>>> hit((size_t)W*Hh);
    for (size_t k = 0; k + 2 < o.ix.size(); k += 3) { const Vec3 a = o.v[o.ix[k]], b = o.v[o.ix[k+1]], c = o.v[o.ix[k+2]];
        const double A = (double)(b.x-a.x)*(c.y-a.y) - (double)(c.x-a.x)*(b.y-a.y); if (std::fabs(A) < 1e-14) continue; const int s = A > 0 ? 1 : -1;
        const auto lo = [](float x, float y, float z) { return std::min(x, std::min(y, z)); }; const auto hi = [](float x, float y, float z) { return std::max(x, std::max(y, z)); };
        for (int j = std::max(0, (int)((lo(a.y,b.y,c.y)-y0)/d)-1); j < Hh && y0+(j+.5)*d <= hi(a.y,b.y,c.y); ++j) for (int i = std::max(0, (int)(lo(a.x,b.x,c.x)/d)-1); i < W && (i+.5)*d <= hi(a.x,b.x,c.x); ++i) {
            const double x = (i+.5031)*d, y = y0+(j+.5017)*d, u = ((x-a.x)*(c.y-a.y) - (c.x-a.x)*(y-a.y))/A, v = ((b.x-a.x)*(y-a.y) - (x-a.x)*(b.y-a.y))/A;
            if (u >= 0 && v >= 0 && u+v <= 1) hit[(size_t)j*W+i].push_back({ (float)(a.z+u*(b.z-a.z)+v*(c.z-a.z)), s }); } }
    double sum[kCuts] = {}, sy[kCuts] = {}, sz[kCuts] = {};
    for (int j = 0; j < Hh; ++j) for (int i = 0; i < W; ++i) { auto& h = hit[(size_t)j*W+i]; std::sort(h.begin(), h.end()); int in = 0;
        for (size_t k = 0; k + 1 < h.size(); ++k) { in -= h[k].second; if (in <= 0) continue; const int n = std::max(1, (int)((h[k+1].first-h[k].first)/d)); const float step = (h[k+1].first-h[k].first)/n;
            for (int q = 0; q < n; ++q) { const Vec3 p((i+.5f)*d, y0+(j+.5f)*d, h[k].first+(q+.5f)*step); const int c = partAt(o, p); const double v = (double)d*d*step*1000; sum[c] += v; sy[c] += v*p.y; sz[c] += v*p.z; } } }
    for (int c = 0; c < kCuts; ++c) { o.part[c] = sum[c]*(c <= cHead ? 2 : 1); o.y[c] = sum[c] > 0 ? sy[c]/sum[c] : 0; o.z[c] = sum[c] > 0 ? sz[c]/sum[c] : 0; }
}
static void measure(One& o, const std::string& keep) {
    const double t0 = forge::now(); std::string at = o.name; for (char& c : at) if (c == ' ') c = '_'; at = keep + "/" + at + ".body";
    if (keep.empty() || !file(o, at, false)) { make(o); if (!keep.empty()) file(o, at, true); }
    o.litres = volumeOf(o.v, o.ix)*1000; cut(o);
    BodySpec s; s.age = o.w.age; s.height = kRefHeight; s.female = o.w.female ? 1.f : 0.f; const FitBody k = fitFromShape(s, o.w.shape);
    o.kg = massOf(k); o.fat = k.fat; o.lean = leanOf(k); o.bmi = o.kg/sq((double)s.height); o.muscle = muscleOf(k);
    const BodyMass bm = bodyMassOf(k, s); for (int c = 0; c < kCuts; ++c) o.rule[c] = bm.share[c <= cHead ? c : 4 + 2*(c-4)]; o.ruleY = bm.com.y; o.ruleZ = bm.com.z;
    const double air = (o.w.female ? 2.4 : 3.0) + .1;     // litres: lungs at rest, gas in the gut
    o.want = o.fat/.9007 + o.lean/1.100 + air; o.seconds = forge::now()-t0;
}
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); bool where = false, grid = false, people = false, ages = false; int figure = -1, sex = -1; std::string keep, like;
    for (int i = 1; i < argc; ++i) { const bool more = i+1 < argc; if (!strcmp(argv[i], "-grid")) grid = true; else if (!strcmp(argv[i], "-where")) where = true; else if (!strcmp(argv[i], "-people")) people = true; else if (!strcmp(argv[i], "-ages")) ages = true; else if (!strcmp(argv[i], "-f")) sex = 1; else if (!strcmp(argv[i], "-m")) sex = 0;
        else if (!strcmp(argv[i], "-figure") && more) figure = atoi(argv[++i]); else if (!strcmp(argv[i], "-keep") && more) keep = argv[++i]; else if (!strcmp(argv[i], "-like") && more) like = argv[++i]; else { printf("what is '%s'?\n", argv[i]); return 2; } }
    if (!grid && !ages) people = true; if (!keep.empty()) std::filesystem::create_directories(keep);
    static const char* names[] = { "ordinary", "thin", "runner", "athlete", "bodybuilder", "strongman", "stout", "obese" }; std::vector<One> all;
    for (int f = 0; f < 2; ++f) { if (sex >= 0 && f != sex) continue; const std::string who = f ? "woman " : "man "; char t[64]; auto put = [&](const std::string& n, const Who& w) { if (!like.empty() && n.find(like) == std::string::npos) return; One o; o.name = who+n; o.w = w; o.w.female = f != 0; all.push_back(o); };
        if (people) { for (int k = 0; k < (int)Figure::Count; ++k) if (figure < 0 || k == figure) { Who w; w.shape = figureShape((Figure)k); put(names[k], w); } if (figure < 0) for (uint32_t s : { 3u, 5u }) put("seed " + std::to_string(s), personWho(s, f != 0)); }
        if (ages) for (int a : { 20, 45, 75, 90 }) { Who w; w.age = (float)a; put("age " + std::to_string(a), w); }
        if (grid) for (float m : { 0.f, 1.f, 2.f }) for (float a : { 0.f, .3f, 1.f, 2.f }) { Who w; w.shape.setMuscle(m); w.shape.fat = a; snprintf(t, sizeof t, "m%.1f f%.1f", m, a); put(t, w); } }
    std::atomic<size_t> next{0}; std::vector<std::thread> crew; std::mutex say; int bad = 0;
    printf("%-20s %7s %6s %6s | %8s %8s %7s | share of the volume, %%:", "", "kg", "index", "fat", "mesh, l", "wanted", "off"); for (const char* n : kCutName) printf(" %s", n); printf("\n");
    for (int t = 0; t < 2; ++t) crew.emplace_back([&] { for (size_t i; (i = next++) < all.size(); ) { One& o = all[i]; measure(o, keep); std::lock_guard<std::mutex> lock(say);
        const double e = o.litres/o.want - 1; const bool fine = std::fabs(e) <= .05; bad += !fine; double sum = 0; for (int c = 0; c < kCuts; ++c) sum += o.part[c]*(c > cHead ? 2 : 1);
        printf("%-20s %7.1f %6.1f %5.1f%% | %8.1f %8.1f %+6.1f%% %-4s |", o.name.c_str(), o.kg, o.bmi, 100*o.fat/o.kg, o.litres, o.want, 100*e, fine ? "ok" : "FAIL"); for (int c = 0; c < kCuts; ++c) printf(" %5.2f", 100*o.part[c]/sum); printf(" | columns %+.1f%% (%.0f s)\n", 100*(sum/o.litres-1), o.seconds); { static const double rho[kCuts] = { 1.01, 1.02, .93, 1.07, 1.06, 1.09, 1.12, 1.05, 1.08, 1.09 }; double M = 0, y = 0, z = 0;       // kg a litre, parts of living people; the chest holds the air
            for (int c = 0; c < kCuts; ++c) { const double g = o.part[c]*rho[c]*(c > cHead ? 2 : 1); M += g; y += g*o.y[c]; z += g*o.z[c]; } printf("%-20s   share of the mass, %%, skin / rules:", ""); for (int c = 0; c < kCuts; ++c) printf(" %.1f/%.1f", 100*o.part[c]*rho[c]/M, 100*o.rule[c]); printf("; centre z %.0f/%.0f mm\n", 1000*z/M, 1000*o.ruleZ); }
        if (where) { printf("%-20s   height, mm:", ""); for (int c = 0; c < kCuts; ++c) printf(" %4.0f", o.y[c]*1000); printf("   forward, mm:"); for (int c = 0; c < kCuts; ++c) printf(" %3.0f", o.z[c]*1000); printf("\n"); } o.v.clear(); o.ix.clear(); } });
    for (auto& t : crew) t.join(); printf("%d of %zu off by more than 5%%\n", bad, all.size()); return bad ? 1 : 0;
}
