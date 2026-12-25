// hair_strands.cpp - the motion of strand hair, on the very text the card runs
// (shaders/hair_sim.hlsli through src/hair/HairKernel.h).
//   tools\hair\hair.bat build test
//   tools\hair\hair.bat test                  (a ball with hair on it, and build/forge/hair/bob.hair when it is there)
// What must hold: no segment gets longer, nothing is NaN, nothing enters the head,
// the style stands by itself, and all of it at 15 to 144 frames a second, in a gale,
// after a jump across the map and 8 km from the origin.
#include "../src/hair/HairAsset.h"
#include "../src/hair/HairKernel.h"
#include <cstdarg>
#include <cstdio>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include <random>
using namespace pm;
using namespace pm::hairk;

static int bad = 0, good = 0; static std::mutex say;
static void check(bool ok, const char* fmt, ...) { char b[400]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); std::lock_guard<std::mutex> l(say); printf("%s %s\n", ok ? "  ok  " : " FAIL ", b); ok ? ++good : ++bad; }
static Vec3 v3(const HairF4& a) { return Vec3(a.x, a.y, a.z); }
static Vec3 v3(const float3& a) { return Vec3(a.x, a.y, a.z); }
static float4 q4(const Quat& q) { return float4(q.x, q.y, q.z, q.w); }

struct Body { Vec3 head; Quat headRot, chestRot; Vec3 wind; float gust = 0; bool jump = false; };
struct Result { float stretch = 0, inHead = 0, inTrunk = 0, fastest = 0, stillSpeed = 0, restMean = 0, restWorst = 0; bool finite = true; std::vector<Vec3> end; };

struct Bench {
    HairAsset a; Vec3 chest; std::vector<float> solid; int G = 0;
    void ready() { solid = a.head.d; solid.insert(solid.end(), a.trunk.d.begin(), a.trunk.d.end()); G = a.guides(); }
    // `at` gives the body at a time; `frames` gives the length of the n-th frame.
    Result run(float seconds, const std::function<float(int)>& frame, const std::function<Body(float)>& at, Vec3 offset = Vec3(), int every = 1) const {
        Result r; solids() = solid.data(); const int N = HAIR_N;
        struct G1 { float3 p[HAIR_N], v[HAIR_N]; float4 rest[HAIR_N], aim[HAIR_N]; int g; }; std::vector<G1> gs;
        for (int g = 0; g < G; g += every) { G1 s; s.g = g; for (int i = 0; i < N; ++i) { const HairF4 &q = a.rest[(size_t)g*N + i], &w = a.aim[(size_t)g*N + i]; s.rest[i] = float4(q.x,q.y,q.z,q.w); s.aim[i] = float4(w.x,w.y,w.z,w.w); s.p[i] = float3(q.x,q.y,q.z); } gs.push_back(s); }
        float t = 0; Body was = at(0); was.head = was.head + offset; bool first = true;
        auto box = [](const HairSolid& g, uint32_t f) { HairSolidBox b; b.lo = float4(g.lo.x,g.lo.y,g.lo.z,g.cell); b.size.x = (uint32_t)g.n[0]; b.size.y = (uint32_t)g.n[1]; b.size.z = (uint32_t)g.n[2]; b.size.w = f; return b; };
        for (int n = 0; t < seconds; ++n) {
            const float dt = frame(n); t += dt; Body now = at(t); now.head = now.head + offset;
            HairMove m; m.headRot0 = q4(was.headRot); m.headRot1 = q4(now.headRot); const Vec3 go = now.head - was.head; const bool jump = first || now.jump || length(go) > 90*dt + .2f;
            m.travel = jump ? float4(0,0,0,dt) : float4(go.x,go.y,go.z,dt); m.trunkRot0 = q4(was.chestRot); m.trunkRot1 = q4(now.chestRot);
            // The neck: the chest hangs under the head, which turns on its top.
            m.trunkPos0 = m.trunkPos1 = float4(chest.x,chest.y,chest.z,0); m.air = float4(now.wind.x,now.wind.y,now.wind.z,t); m.gravity = float4(0,-9.81f,0,now.gust);
            m.bend = hairBendDefault(); m.loss = hairLossDefault(); m.count.x = (uint)gs.size(); m.count.y = (uint)std::min(12.f, std::max(1.f, std::ceil(dt*120 - .01f))); m.count.z = jump; m.count.w = 0;
            m.head = box(a.head, 0); m.trunk = box(a.trunk, (uint32_t)a.head.d.size());
            const float3 hv(jump ? 0 : go.x/dt, jump ? 0 : go.y/dt, jump ? 0 : go.z/dt); float fast = 0;
            for (G1& s : gs) { hairGuide(m, s.p, s.v, s.rest, s.aim, a.seg[s.g], a.phase[s.g], a.hold[s.g]);
                for (int i = 0; i < N; ++i) { if (!std::isfinite(s.p[i].x + s.p[i].y + s.p[i].z + s.v[i].x + s.v[i].y + s.v[i].z)) r.finite = false;
                    if (i > 1) { r.stretch = std::max(r.stretch, std::fabs(length(s.p[i] - s.p[i-1])/a.seg[s.g] - 1)); fast = std::max(fast, length(s.v[i] - hv));
                        r.inHead = std::max(r.inHead, -a.head.at(v3(hairUnturn(m.headRot1, s.p[i])))); r.inTrunk = std::max(r.inTrunk, -a.trunk.at(v3(hairUnturn(m.trunkRot1, s.p[i] - float3(chest.x,chest.y,chest.z))))); } } }
            r.fastest = std::max(r.fastest, fast); r.stillSpeed = fast; was = now; first = false; }
        double sum = 0; int c = 0; for (G1& s : gs) for (int i = 0; i < N; ++i) { const Vec3 p = v3(hairUnturn(q4(was.headRot), s.p[i])); r.end.push_back(p); if (i > 1) { const float e = length(p - v3(a.rest[(size_t)s.g*N + i])); sum += e; ++c; r.restWorst = std::max(r.restWorst, e); } } r.restMean = (float)(sum/std::max(1, c)); return r;
    }
};
static float apart(const Result& a, const Result& b) { double s = 0; for (size_t i = 0; i < a.end.size(); ++i) s += length(a.end[i] - b.end[i]); return (float)(s/std::max<size_t>(1, a.end.size())); }

// A ball for a head, a slab for shoulders, hair standing off it: no file needed.
static Bench ball() {
    Bench b; b.a.name = "ball"; const float R = .095f; b.chest = Vec3(0, -.26f, 0);
    auto fill = [](HairSolid& s, Vec3 lo, Vec3 hi, float cell, const std::function<float(const Vec3&)>& f) { s.lo = lo; s.cell = cell; s.n[0] = (int)((hi.x-lo.x)/cell) + 2; s.n[1] = (int)((hi.y-lo.y)/cell) + 2; s.n[2] = (int)((hi.z-lo.z)/cell) + 2; for (int z = 0; z < s.n[2]; ++z) for (int y = 0; y < s.n[1]; ++y) for (int x = 0; x < s.n[0]; ++x) s.d.push_back(f(lo + Vec3((float)x,(float)y,(float)z)*cell)); };
    fill(b.a.head, Vec3(-.17f,-.17f,-.17f), Vec3(.17f,.17f,.17f), .006f, [&](const Vec3& p) { return length(p) - R; });
    fill(b.a.trunk, Vec3(-.3f,-.1f,-.2f), Vec3(.3f,.16f,.2f), .01f, [](const Vec3& p) { return p.y - .03f; });
    std::mt19937 g(3); std::uniform_real_distribution<float> u(-1, 1);
    while (b.a.guides() < 160) { Vec3 d(u(g), u(g), u(g)); const float l = length(d); if (l < .2f || l > 1 || d.y/l < -.1f) continue; d = d/l; const float seg = .010f + .006f*std::fabs(u(g)); Vec3 p = d*R, dir = d;
        for (int i = 0; i < HAIR_N; ++i) { HairF4 r; r.x = p.x; r.y = p.y; r.z = p.z; r.w = std::max(.0015f, (length(p) - R)*.5f); b.a.rest.push_back(r); dir = normalize(dir + Vec3(0,-.30f,0)); if (length(p + dir*seg) < R + .004f) dir = normalize(dir + p*(1.2f/length(p))); HairF4 q; q.x = dir.x; q.y = dir.y; q.z = dir.z; q.w = .6f; b.a.aim.push_back(q); p = p + dir*seg; }
        b.a.seg.push_back(seg); b.a.phase.push_back(u(g)*3.14f); b.a.hold.push_back(0); }
    b.ready(); return b;
}

static Quat yaw(float a) { return Quat::axisAngle(Vec3(0,1,0), a); }
static Body stand(float) { return Body(); }
static Body turning(float t) { Body b; const float s = t < .4f ? 0 : t < 2.2f ? std::sin((t - .4f)/1.8f*6.2831853f*2) : 0; b.headRot = yaw(1.15f*s); b.chestRot = yaw(.25f*s); return b; }
static Body running(float t) { Body b; const float r = std::min(t, 3.f), sp = 5.2f, w = 6.2831853f*2.8f, on = t < 3 ? 1.f : 0.f; b.head = Vec3(.015f*std::sin(w*.5f*r), .045f*std::sin(w*r), sp*r); b.headRot = Quat::axisAngle(Vec3(1,0,0), .06f*on*std::sin(w*r)); return b; }
static Body gale(float) { Body b; b.wind = Vec3(22, 0, 12); b.gust = 1; return b; }
static Body hop(float t) { Body b; if (t > 1) b.head = Vec3(900, 40, -1300); return b; }
static Body fall(float t) { Body b; const float a = std::min(t, 1.4f); b.head = Vec3(0, -.5f*9.81f*a*a, 0); return b; }

static void bench(const Bench& b, const char* name, int every, float sagMean) {
    struct Case { const char* what; float secs; std::function<Body(float)> at; }; const std::vector<Case> cases = { {"standing",3,stand}, {"turning the head",4,turning}, {"running and stopping",6,running}, {"wind of 25 m/s",3,gale}, {"a jump across the map",2.5f,hop}, {"falling and landing",3.5f,fall} };
    const int fps[4] = { 15, 30, 60, 144 }; std::vector<Result> R(cases.size()*4); std::atomic<int> next{0}; std::vector<std::thread> th;
    for (unsigned k = 0; k < 6; ++k) th.emplace_back([&] { for (int i; (i = next++) < (int)R.size();) { const Case& c = cases[i/4]; const float dt = 1.f/fps[i%4]; R[i] = b.run(c.secs, [dt](int) { return dt; }, c.at, Vec3(), every); } }); for (auto& t : th) t.join();
    for (size_t c = 0; c < cases.size(); ++c) { Result w; float drift = 0; for (int k = 0; k < 4; ++k) { const Result& r = R[c*4 + k]; w.finite &= r.finite; w.stretch = std::max(w.stretch, r.stretch); w.inHead = std::max(w.inHead, r.inHead); w.inTrunk = std::max(w.inTrunk, r.inTrunk); w.fastest = std::max(w.fastest, r.fastest); drift = std::max(drift, apart(r, R[c*4 + 2])); }
        check(w.finite && w.stretch < .002f && w.inHead < .004f && w.inTrunk < .008f, "%s, %s, 15 to 144 fps: stretched %.3f%%, %.1f mm into the head, %.1f mm into the trunk, %.1f m/s at most", name, cases[c].what, w.stretch*100, std::max(0.f, w.inHead)*1000, std::max(0.f, w.inTrunk)*1000, w.fastest);
        if (c != 3) check(drift < .006f, "%s, %s: where it comes to rest differs by %.1f mm between frame rates", name, cases[c].what, drift*1000); }
    for (int k = 0; k < 4; ++k) { const Result& r = R[k]; check(r.restMean < sagMean && r.stillSpeed < .03f, "%s at %d fps stands by itself: %.1f mm from the drawn style (worst %.0f), moving %.1f mm/s", name, fps[k], r.restMean*1000, r.restWorst*1000, r.stillSpeed*1000); }
    { std::mt19937 g(5); std::vector<float> dts; for (int i = 0; i < 4000; ++i) dts.push_back(1.f/(15 + (float)(g()%130))); const Result r = b.run(6, [&](int n) { return dts[(size_t)n % dts.size()]; }, running, Vec3(), every); check(r.finite && r.stretch < .002f && r.fastest < 14.5f && apart(r, R[2*4 + 2]) < .006f, "%s, a different length of every frame: ends %.1f mm from the even one", name, apart(r, R[2*4 + 2])*1000); }
    { const Result r = b.run(6, [](int) { return 1/60.f; }, running, Vec3(7900, 60, -6200), every); check(r.finite && r.stretch < .002f && apart(r, R[2*4 + 2]) < .006f, "%s, 10 km from the origin: ends %.1f mm from the same run at the origin", name, apart(r, R[2*4 + 2])*1000); }
}

int main(int argc, char** argv) {
    bench(ball(), "ball", 1, 1.f);              // it is not grown to hold itself: only the rest of the promises
    Bench b; std::string err; if (!b.a.load(argc > 1 ? argv[1] : "build/forge/hair/bob.hair", err)) printf("  --   no grown style: %s\n", err.c_str());
    else { b.ready(); b.chest = Vec3(0, -.24f, 0); if (argc > 2) b.chest = Vec3(0, (float)atof(argv[2]), 0); bench(b, b.a.name.c_str(), 9, .004f); }
    printf("%d good, %d bad\n", good, bad); return bad ? 1 : 0;
}
