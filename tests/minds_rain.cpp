// minds_rain.cpp - what people do about rain: under the awnings, more than one to an awning, and out again
// when it stops.   bash tools/city/test.sh minds_rain src/game/Minds*.cpp src/game/Soul*.cpp
#include "minds_run.h"
#include <cstdio>
#include <map>
#include <set>
using namespace pm;
static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-52s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static MindsRun r;
    r.withSouls = true;
    r.build();
    struct Got { int most = 0, shared = 0, wetOnes = 0, close = 0; double mean = 0.0; };
    auto watch = [&](float rain, float secs) {
        Got g; int n = 0; std::set<int> both; std::set<uint32_t> seen;
        r.f.rain = rain;
        for (int i = 0; i < (int)(secs * 30.0f); ++i) {
            r.step(1.0f / 30.0f);
            if (i % 15) continue;
            std::map<int, std::vector<const MindBody*>> at; int in = 0;
            for (const MindBody& b : r.minds.bodies()) if (b.nook >= 0) { ++in; at[b.nook].push_back(&b); seen.insert(b.key); }
            for (auto& a : at) {
                if (a.second.size() > 1) both.insert(a.first);
                for (size_t x = 0; x < a.second.size(); ++x) for (size_t y = 0; y < x; ++y) g.close += lengthXZ(a.second[x]->pos - a.second[y]->pos) < 0.42f;
            }
            g.most = std::max(g.most, in); g.mean += in; ++n;
        }
        g.mean /= n; g.shared = (int)both.size(); g.wetOnes = (int)seen.size();
        return g;
    };
    r.go(Vec3(0, 1.7f, 0), 12.6f, 0.0f);
    const Got dry = watch(0.0f, 15.0f), light = watch(0.4f, 40.0f), heavy = watch(0.9f, 70.0f);
    int left = 0;
    r.f.rain = 0.0f;
    for (int i = 0; i < 30 * 6; ++i) r.step(1.0f / 30.0f);
    for (const MindBody& b : r.minds.bodies()) left += b.nook >= 0;
    check(dry.most == 0, "nobody shelters from nothing", fmt("%d", dry.most));
    check(light.mean < heavy.mean && heavy.wetOnes >= 6, "the harder it rains, the more stand under awnings", fmt("%.1f in a shower, %.1f in a downpour; %d people in seventy seconds", light.mean, heavy.mean, heavy.wetOnes));
    check(heavy.shared >= 2, "... and more than one under the same", fmt("%d awnings shared", heavy.shared));
    check(heavy.close == 0, "... but not in one another", fmt("%d times", heavy.close));
    check(left == 0, "when it stops they go on", fmt("%d still there", left));
    r.minds.setLegs(nullptr);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
