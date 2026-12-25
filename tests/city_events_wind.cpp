// city_events_wind.cpp - litter, steam, washing and flags, in a calm and in a gale.
//   city_events_wind.exe                      the checks
//   city_events_wind.exe pictures             build_ny/ev/wind_N.bmp
#include "city_events_town.h"
#include "../src/world/NyEventThingsWind.h"
#include "../src/world/NyHarbourKit.h"
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what, double got = -1e9) {
    if (got > -1e8) std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got); else std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}
Town town;
bool good(const Mat4& m) { for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) if (!std::isfinite(m.m[i][k])) return false; return true; }

void shot(WindBlown& w, const Vec3& eye, const Vec3& at, const char* file) {
    std::vector<NyPart> parts;
    town.around(parts, at, 60);
    NyPart q;
    for (const NyModel& m : w.models) for (const Mat4& t : m.at) nykit::append(q, m.part, t);
    for (const WindBlown::Puff& p : w.steam()) nymesh::ball(q.of(NySkin::Plaster), p.pos, Vec3(p.size, p.size, p.size) * .5f, Vec3(.6f, .6f, .6f), 4, 6);
    parts.push_back(std::move(q));
    nyPicture(parts, eye, at, 50, file);
}
}

int main(int argc, char**) {
    const double t0 = nowMs();
    town.build();
    WindBlown w;
    const double t1 = nowMs();
    w.init(town.city, town.tops);
    std::printf("%.0f ms; %zu grates, %zu flags, %zu lines of washing\n", nowMs() - t1, w.grates().size(), w.masts().size(), w.washing().size());
    int bad = 0;
    for (const NyModel& m : w.models) { const NyFaults f = nyCheck(std::vector<NyPart>(1, m.part), false); if (f.all() || m.part.empty() || m.part.range <= 0) { std::printf("  model %d: nan %d tint %d twisted %d wide %d\n", (int)(&m - w.models.data()), f.nan, f.tint, f.twisted, f.wide); ++bad; } }
    check(bad == 0, "every model is sound", bad);
    check(w.grates().size() > 30 && w.masts().size() >= 6 && w.washing().size() > 20, "there is something to blow all over town");
    const Vec3 eye(200, 1.7f, -330);
    if (argc > 1) {
        w.weather(Vec3(5, 0, 3), 0);
        for (int i = 0; i < 300; ++i) w.update(i / 30.0, 12, eye);
        shot(w, eye + Vec3(0, .6f, 0), eye + Vec3(3, -1.2f, 9), "build_ny/ev/wind_0.bmp");
        int k = 1;
        for (float v : { .3f, 3.0f, 9.0f }) {
            w.weather(Vec3(v, 0, .3f * v), 0);
            const Vec3 m = w.masts()[3].at, l = lerp(w.washing()[4].a, w.washing()[4].b, .5f), g = w.grates()[5];
            for (int i = 0; i < 60; ++i) w.update(20 * k + i / 30.0, 12, m);
            shot(w, m + Vec3(2, 5, -7), m + Vec3(0, 5.6f, 0), ("build_ny/ev/wind_" + std::to_string(k++) + ".bmp").c_str());
            for (int i = 0; i < 60; ++i) w.update(20 * k + i / 30.0, 12, l);
            shot(w, l + Vec3(4, 1.0f, -5), l - Vec3(0, .6f, 0), ("build_ny/ev/wind_" + std::to_string(k++) + ".bmp").c_str());
            if (v > 2 && v < 5) { for (int i = 0; i < 60; ++i) w.update(20 * k + i / 30.0, 12, g); shot(w, g + Vec3(3, 1.7f, -7), g + Vec3(0, 1, 0), "build_ny/ev/wind_9.bmp"); }
        }
        return 0;
    }
    std::printf("two minutes in every weather\n");
    int nan = 0, wall = 0, under = 0, over = 0, moved[4] = {}, still[4] = {};
    float seams = 0;
    double worst = 0, sum = 0; int frames = 0;
    const float speed[4] = { .5f, 3.5f, 9.0f, 9.0f };
    for (int sky = 0; sky < 4; ++sky) {
        w.init(town.city, town.tops, 5u + (uint32_t)sky);
        w.weather(Vec3(speed[sky] * .8f, 0, speed[sky] * .6f), sky == 3 ? 1.0f : 0.0f);
        for (int i = 0; i < 60 * 120; ++i) {
            const Vec3 at = eye + Vec3(0, 0, .8f * (float)i / 60);
            if (i % 200 < 80) w.wake(at + Vec3(-4, 0, -20.0f + 11.0f * (float)(i % 200) / 60), Vec3(0, 0, 11), 1.2f);
            const double a = nowMs();
            w.update(1000 + i / 60.0, 12, at);
            const double d = nowMs() - a;
            sum += d; ++frames; if (i > 2) worst = std::max(worst, d);
            if (i % 2) continue;
            for (const NyModel& m : w.models) for (const Mat4& t : m.at) nan += !good(t);
            for (const WindBlown::Scrap& s : w.scraps()) {
                if (s.pos.y < -400) continue;
                ++(s.rests ? still : moved)[sky];
                wall += town.tops.wallBetween(s.pos.x, s.pos.z, s.pos.x, s.pos.z, s.pos.y + .06f);
                under += s.pos.y < -.01f && !town.tops.noGround(s.pos.x, s.pos.z, s.pos.y);
                over += s.pos.y > 14;
                if (s.rests) { float y; const bool top = town.tops.below(s.pos.x, s.pos.z, s.pos.y + .02f, y); under += std::fabs(s.pos.y - (top ? std::max(y, 0.0f) : 0.0f)) > .13f; }
            }
            // The flag's strips hold together.
            for (size_t f = 0; f < w.models[WindBlown::Flag0].at.size(); ++f)
                for (int k = 0; k < 5; ++k) seams = std::max(seams, length(transformPoint(w.models[(size_t)(WindBlown::Flag0 + k)].at[f], Vec3(0, -1, 1)) - transformPoint(w.models[(size_t)(WindBlown::Flag0 + k + 1)].at[f], Vec3(0, -1, 0))));
        }
        std::printf("  %.1f m/s%s: %d%% of the litter on the move\n", speed[sky], sky == 3 ? " and rain" : "", 100 * moved[sky] / std::max(1, moved[sky] + still[sky]));
    }
    check(nan == 0, "nothing is nan", nan);
    check(wall == 0, "nothing blows into a wall", wall);
    check(under == 0, "what lies lies on something", under);
    check(over == 0, "nothing goes over the roofs", over);
    check(seams < 1e-3f, "the flag has no holes", seams);
    check(moved[0] * 12 < still[0] && moved[1] * 25 > still[1] && moved[2] > still[2] && moved[3] < moved[2] / 2, "more wind moves more, and rain sticks it down");
    // The same at any rate of frames.
    std::vector<Vec3> ref;
    float off = 0;
    for (int fps : { 60, 15, 240 }) {
        w.init(town.city, town.tops, 9);
        w.weather(Vec3(6, 0, 2), 0);
        for (int i = 0; i <= 12 * fps; ++i) w.update((double)i / fps, 12, eye);
        std::vector<Vec3> p;
        for (const WindBlown::Scrap& s : w.scraps()) p.push_back(s.pos);
        if (ref.empty()) ref = p;
        for (size_t i = 0; i < p.size(); ++i) off = std::max(off, length(p[i] - ref[i]));
    }
    check(off < .02f, "15, 60 and 240 frames a second agree", off);
    std::printf("  %.4f ms a frame, one at most %.3f\n", sum / frames, worst);
    check(sum / frames < .15, "it is cheap", sum / frames);
    std::printf("%d failed, %.1f s\n", failed, (nowMs() - t0) / 1000);
    return failed != 0;
}
