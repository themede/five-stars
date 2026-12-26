// NyUnderToday.cpp - what is only there today: the water between the rails after a
// long rain, with drops coming through the roof into it, and the trestle before a
// stair that is shut.
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;

namespace {
float g_water[64] = {};
int   g_shut[16];
int   g_shuts = 0;
constexpr float kLong = 6.0f;              // of one sheet of water, along the track

struct Today final : NyMover {
    enum { Sheet, Ring, Drop, Trestle, Count };
    Today() {
        models.resize(Count);
        const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
        // Dark, a little brown, and smooth: metal is what takes a reflection here.
        facing(models[Sheet].part.of(S::Metal), Y, X * -1.32f - Z * (0.5f * kLong), X * 1.32f - Z * (0.5f * kLong), X * 1.32f + Z * (0.5f * kLong), X * -1.32f + Z * (0.5f * kLong), Vec3(.030f, .033f, .030f));
        SimpleMeshData& ring = models[Ring].part.of(S::Metal);
        for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12.0f, b = TWO_PI * (float)(i + 1) / 12.0f;
            auto at = [&](float t, float r) { return Vec3(std::cos(t) * r, 0, std::sin(t) * r); };
            facing(ring, Y, at(a, 0.86f), at(b, 0.86f), at(b, 1.0f), at(a, 1.0f), Vec3(.20f, .21f, .20f));
        }
        SimpleMeshData& drop = models[Drop].part.of(S::Metal);
        for (const Vec3& n : { X, Z }) for (float s : { -1.0f, 1.0f }) { const Vec3 q = cross(Y, n) * 0.004f; facing(drop, n * s, q * -1.0f - Y * 0.06f, q - Y * 0.06f, q + Y * 0.06f, q * -1.0f + Y * 0.06f, Vec3(.45f, .47f, .48f)); }
        // The trestle: +z is towards who comes down the street.
        SimpleMeshData &w = models[Trestle].part.of(S::Wood), &m = models[Trestle].part.of(S::Metal);
        for (float x : { -0.62f, 0.62f }) for (float z : { -1.0f, 1.0f }) bar(w, Vec3(x, 0, 0.26f * z), Vec3(x, 1.02f, 0.03f * z), 0.022f, Vec3(.60f, .30f, .06f));
        for (float y : { 0.92f, 0.52f }) for (int i = 0; i < 8; ++i) {
            const float a = -0.74f + 0.185f * (float)i, b = a + 0.185f;
            const Vec3 c = i & 1 ? Vec3(.66f, .64f, .58f) : Vec3(.62f, .16f, .03f);
            for (float s : { -1.0f, 1.0f }) facing(w, Z * s, Vec3(a, y - 0.09f, s * 0.05f), Vec3(b, y - 0.09f, s * 0.05f), Vec3(b, y + 0.09f, s * 0.05f), Vec3(a, y + 0.09f, s * 0.05f), c);
            facing(w, Y, Vec3(a, y + 0.09f, -0.05f), Vec3(b, y + 0.09f, -0.05f), Vec3(b, y + 0.09f, 0.05f), Vec3(a, y + 0.09f, 0.05f), c * 0.8f);
        }
        for (float s : { -1.0f, 1.0f }) {
            const Panel p = Panel::facing(Vec3(0, 1.10f, 0.03f * s), Z * s);
            plate(m, p, -0.44f, -0.08f, 0.44f, 0.24f, 0, ink::yellow);
            paintWord(m, p, "STAIR CLOSED", 0, 0.14f, 0.095f, 0.004f, ink::black);
            paintWord(m, p, "USE THE OTHER CORNER", 0, 0.0f, 0.060f, 0.004f, ink::black);
        }
    }
    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        for (int i = 0; i < g_shuts; ++i) {
            const Stair& q = allStairs()[(size_t)g_shut[i]];
            if (lengthXZ(q.mouth - eye) > 70.0f || eye.y < -5.0f) continue;
            models[Trestle].at.push_back(matFromQuatPos(quatFromBasis(cross(Vec3(0, 1, 0), -q.down), Vec3(0, 1, 0), -q.down), q.mouth + q.down * 0.62f));
        }
        if (eye.y > -2.0f) return;
        for (int i = 0; i < stationCount() && i < 64; ++i) {
            if (g_water[i] < 0.02f) continue;
            const Station& t = stationAt(i);
            const Way w = wayOf(t.line);
            if (length(w.p(middle(t.line, t.mid), t.rail, t.mid) - eye) > 60.0f + t.half) continue;
            const Quat turn = w.ns ? Quat() : Quat::rotY(HALF_PI);
            const float y = t.rail - kBed + g_water[i];
            const int n = (int)(2.0f * t.half / kLong);
            for (int j = 0; j < n; ++j) {
                const float s = t.mid - t.half + kLong * ((float)j + 0.5f), m = middle(t.line, s), h = spread(t.line, s);
                for (float e : { -1.0f, 1.0f }) {
                    if (h == 0.0f && e > 0) continue;
                    const Vec3 at = w.p(m + e * h, y, s);
                    if (length(at - eye) > 60.0f) continue;
                    models[Sheet].at.push_back(matFromQuatPos(turn, at));
                    if (length(at - eye) > 24.0f) continue;
                    for (uint32_t d = 0; d < 2; ++d) {           // a leak keeps its place and its time
                        const uint32_t id = (uint32_t)(i * 977 + j * 31) * 4u + d + (e > 0 ? 2u : 0u);
                        const double whole = 1.1 + 2.2 * hash01(id), u = std::fmod(seconds + 9.0 * hash01(id + 7u), whole);
                        const Vec3 p = at + w.across() * (1.1f * (hash01(id + 3u) - 0.5f)) + w.along() * (kLong * (hash01(id + 5u) - 0.5f));
                        const float high = 3.6f, fall = std::sqrt(2.0f * high / 9.8f);
                        if (u < fall) models[Drop].at.push_back(matFromQuatPos(Quat(), p + Vec3(0, high - 4.9f * (float)(u * u), 0)));
                        else if (u < fall + 0.7) { const float r = 0.03f + 0.32f * (float)(u - fall); Mat4 big = matFromQuatPos(Quat(), p + Vec3(0, 0.004f, 0)); for (int c : { 0, 2 }) for (int k = 0; k < 3; ++k) big.m[c][k] *= r; models[Ring].at.push_back(big); }
                    }
                }
            }
        }
    }
};
}
void setWater(int station, float metres) { if (station >= 0 && station < 64) g_water[station] = metres; }
void setStairShut(int stair, bool shut) {
    for (int i = 0; i < g_shuts; ++i) if (g_shut[i] == stair) { if (!shut) g_shut[i] = g_shut[--g_shuts]; return; }
    if (shut && g_shuts < 16) g_shut[g_shuts++] = stair;
}
std::unique_ptr<NyMover> makeNyUnderToday() { return std::make_unique<Today>(); }

}} // namespace pm::nysub
