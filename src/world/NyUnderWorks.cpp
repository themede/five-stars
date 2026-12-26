// NyUnderWorks.cpp - the moving stairs, moving.
//
// A moving stair is a loop of steps on a chain. What one sees of it is a flight whose
// every tread is a little further on than it was, so one flight, drawn once more a
// fraction of a step along, is a whole escalator: only at the two ends do the steps
// sink into the floor, and those few are drawn one by one.
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;

namespace {
constexpr float kRise = 0.178f;
constexpr int   kEndSteps = 5;                           // of a flight, at each end, drawn one at a time
bool g_broken[64][2] = {};

float pitchOf(const Shaft& q) { return std::sqrt(sq(kDeepRun) + sq((q.yTop - q.yBot) / (float)q.rises)); }
const std::vector<Shaft>& shafts() {
    static const std::vector<Shaft> all = [] {
        std::vector<Shaft> v;
        for (int i = 0; i < stationCount(); ++i) if (const Shaft q = shaftOf(i); q.any) v.push_back(q);
        return v;
    }();
    return all;
}
}

void setLaneBroken(int station, int lane, bool broken) { if (station >= 0 && station < 64) g_broken[station][lane & 1] = broken; }
// One up, one down; people keep to the right, so the right hand one is always one's own.
int laneGoes(int station, int lane, double) {
    if (station < 0 || station >= 64 || g_broken[station][lane & 1]) return 0;
    const Station& t = stationAt(station);
    const Way w = wayOf(t.line);
    const Vec3 up = w.along() * (float)t.end, right = cross(Vec3(0, 1, 0), up);
    return dot(right, w.across()) * (lane ? 1.0f : -1.0f) > 0.0f ? 1 : -1;
}

bool carriedBy(const Vec3& feet, double seconds, Vec3& v) {
    if (feet.y > kHallY + 0.6f) return false;
    for (const Shaft& q : shafts()) {
        const Station& t = stationAt(q.station);
        const Way w = wayOf(t.line);
        const Vec3 d = feet - w.o;
        const float a = dot(d, w.across()) - q.mid, s = dot(d, w.along());
        if (std::fabs(std::fabs(a) - kLaneMid) > kLaneHalf + 0.10f) continue;
        const float lo = std::min(q.top, q.foot) - 0.3f, hi = std::max(q.top, q.foot) + 0.3f;
        if (s < lo || s > hi) continue;
        const float along = clampf((s - q.top) / (q.foot - q.top), 0.0f, 1.0f), floor_ = lerpf(q.yTop, q.yBot, along);
        if (std::fabs(feet.y - floor_) > 0.6f) continue;
        const int goes = laneGoes(q.station, a > 0 ? 1 : 0, seconds);
        if (!goes) return false;
        const float p = pitchOf(q), level = along <= 0.0f || along >= 1.0f ? 0.0f : 1.0f;      // the last stride is on the flat
        v = w.along() * (-(float)(goes * q.dir) * kStairSpeed * kDeepRun / p) + Vec3(0, (float)goes * kStairSpeed * std::sqrt(std::max(p * p - kDeepRun * kDeepRun, 0.0f)) / p * level, 0);
        return true;
    }
    return false;
}

namespace {
// One step in its own space: +z the way the stair goes down, y = 0 the tread.
void stepInto(SimpleMeshData& m, const Vec3& at, bool fine) {
    const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1), steel(.30f, .31f, .32f);
    facing(m, Y, at + X * -kLaneHalf, at + X * kLaneHalf, at + X * kLaneHalf + Z * kDeepRun, at + X * -kLaneHalf + Z * kDeepRun, steel);
    facing(m, Z, at + X * -kLaneHalf + Z * kDeepRun, at + X * kLaneHalf + Z * kDeepRun, at + X * kLaneHalf + Z * kDeepRun - Y * kRise, at + X * -kLaneHalf + Z * kDeepRun - Y * kRise, steel * 0.45f);
    if (!fine) return;
    const Vec3 edge(.72f, .50f, .04f), up = Y * 0.004f;
    facing(m, Y, at + X * -kLaneHalf + Z * (kDeepRun - 0.035f) + up, at + X * kLaneHalf + Z * (kDeepRun - 0.035f) + up, at + X * kLaneHalf + Z * kDeepRun + up, at + X * -kLaneHalf + Z * kDeepRun + up, edge);
    for (int i = 0; i < 9; ++i) {                        // the grooves the comb runs in
        const float x = -kLaneHalf + 2.0f * kLaneHalf * ((float)i + 0.5f) / 9.0f;
        facing(m, Y, at + X * (x - 0.014f) + up, at + X * (x + 0.014f) + up, at + X * (x + 0.014f) + Z * (kDeepRun - 0.04f) + up, at + X * (x - 0.014f) + Z * (kDeepRun - 0.04f) + up, steel * 0.5f);
    }
}

struct Works final : NyMover {
    enum { Flight, FlightFine, Step, Count };
    int middleSteps = 0;
    Works() {
        models.resize(Count);
        middleSteps = shafts().empty() ? 0 : shafts()[0].rises - 1 - 2 * kEndSteps;
        for (const Shaft& q : shafts()) middleSteps = std::min(middleSteps, q.rises - 1 - 2 * kEndSteps);
        for (int f = 0; f < 2; ++f) for (int i = 0; i < middleSteps; ++i)
            stepInto(models[(size_t)f].part.of(S::Metal), Vec3(0, -kRise * (float)i, kDeepRun * (float)i), f == 1);
        stepInto(models[Step].part.of(S::Metal), Vec3(), true);
    }
    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        if (eye.y > -1.0f) return;
        for (const Shaft& q : shafts()) {
            const Station& t = stationAt(q.station);
            const Way w = wayOf(t.line);
            const Vec3 heart = w.p(q.mid, 0.5f * (q.yTop + q.yBot), 0.5f * (q.top + q.foot));
            if (length(heart - eye) > 70.0f) continue;
            const float rise = (q.yTop - q.yBot) / (float)q.rises;
            const Vec3 down = w.along() * (float)q.dir, r = cross(Vec3(0, 1, 0), down);
            const Quat turn = quatFromBasis(r, Vec3(0, 1, 0), down);
            for (int lane = 0; lane < 2; ++lane) {
                const int goes = laneGoes(q.station, lane, seconds);
                // How far through one step the chain is; -goes, for +z is down.
                double u = goes ? std::fmod(seconds * (double)kStairSpeed / (double)pitchOf(q), 1.0) : 0.35;
                if (goes > 0) u = 1.0 - u;
                const float phase = (float)u;
                const int steps = q.rises - 1;
                auto at = [&](float i) {                 // the i-th tread down, sinking level with the floor at either end
                    float y = q.yTop - rise * (i + 1.0f);
                    const float ends = 1.6f;
                    if (i < ends) y = lerpf(q.yTop - 0.02f, y, smoothstep01(i / ends));
                    if (i > (float)steps - ends - 1.0f) y = lerpf(y, q.yBot + 0.012f, smoothstep01((i - ((float)steps - ends - 1.0f)) / ends));
                    return w.p(q.mid + (lane ? kLaneMid : -kLaneMid), y, q.top + (float)q.dir * kDeepRun * i) + Vec3(0, 0.022f, 0);
                };
                const bool fine = length(heart - eye) < 24.0f;
                models[fine ? FlightFine : Flight].at.push_back(matFromQuatPos(turn, at((float)kEndSteps + phase)));
                for (int i = -1; i < kEndSteps; ++i) models[Step].at.push_back(matFromQuatPos(turn, at(std::max((float)i + phase, -0.4f))));
                for (int i = kEndSteps + middleSteps; i < steps; ++i) models[Step].at.push_back(matFromQuatPos(turn, at((float)i + phase)));
            }
        }
    }
};
}
std::unique_ptr<NyMover> makeNyUnderWorks() { return std::make_unique<Works>(); }

}} // namespace pm::nysub
