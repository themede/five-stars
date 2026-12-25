// NyElevatedKit.h - what the files of the elevated railway share: where its bents
// and stairs stand, its paint, and the few shapes riveted steel is made of.
// Nobody else includes this; the railway's face to the game is NyElevated.h.
#pragma once
#include <vector>
#include "NyElevated.h"

namespace pm { namespace nyel {

constexpr float kTieTop = 8.86f, kGirderTop = 8.65f;
constexpr float kColumn = 7.75f;           // columns, from the middle: just behind the kerb (7.2)
constexpr float kBentTop = 8.30f, kBentLow = 6.85f;
constexpr float kEdge = 3.55f;             // platform edge; a car's side is at 3.45
constexpr float kBack = 7.30f;             // ... and its back
constexpr float kMezzY = 5.80f, kMezzTop = 8.12f;
// Stairs hang outside the columns: 1.4 m clear between the railings.
constexpr float kStair0 = 8.40f, kStair1 = 9.80f;
constexpr float kRun = 0.28f;
constexpr int   kRisesA = 31, kRisesB = 23;            // pavement to mezzanine, mezzanine to platform
constexpr float kRiseA = kMezzY / kRisesA, kRiseB = (kFloorY - kMezzY) / kRisesB;
constexpr float kRest = 1.2f;                          // the landing half way up the first flight
constexpr float kLanding = 2.0f;

struct StationPlan {
    int   street;
    float z;                               // the middle of the platforms
    float mz0, mz1;                        // the mezzanine, between two bents
    float foot() const { return mz0 - (float)(kRisesA - 2) * kRun - kRest; }
    float top()  const { return mz1 + (float)(kRisesB - 1) * kRun; }
};
struct Span { float z0, z1; bool street; bool mezz; };
struct Plan {
    std::vector<float> bents;
    std::vector<Span>  spans;
    std::vector<StationPlan> stations;
};
Plan makePlan(const NewYork& city);

struct Signal { float z; int way; };       // way +1: read by northbound trains
const std::vector<Signal>& signals();
inline Vec3 lens(const Signal& s, int aspect) {        // 0 red, 1 yellow, 2 green
    return Vec3(kX + (float)s.way * 4.62f, kRailY + 2.55f + 0.26f * (float)aspect, s.z - (float)s.way * 0.16f);
}
inline bool atPlatform(float z, float margin) {
    for (const Station& s : kStation) if (std::fabs(z - s.z) < kPlatformHalf + margin) return true;
    return false;
}
inline bool atCrossover(float z, float margin) {
    for (const auto& c : kCrossover) if (z > c[0] - margin && z < c[1] + margin) return true;
    return false;
}

// Three layers of patches: what shows across the district, what shows across an
// avenue, and what only somebody beside it can see.
struct Kit {
    NyPatches base{ 80.0f, 0.0f }, fine{ 40.0f, 85.0f }, close{ 40.0f, 38.0f };
    NyDetail& out;
    explicit Kit(NyDetail& d) : out(d) {}
    void finish() { base.into(out); fine.into(out); close.into(out); }
};

namespace paint {
const Vec3 kSteel(.115f, .165f, .140f), kSteelDark(.070f, .100f, .088f), kRust(.17f, .095f, .06f);
const Vec3 kRailHead(.42f, .41f, .40f), kTie(.17f, .13f, .095f), kPlank(.36f, .29f, .21f);
const Vec3 kMaroon(.24f, .060f, .045f), kCream(.60f, .52f, .36f), kPane(.05f, .07f, .09f);
const Vec3 kSign(.030f, .055f, .11f), kWhite(.72f, .72f, .68f), kConcrete(.46f, .45f, .42f);
const Vec3 kWarm(1.0f, .78f, .50f);
}

// A bar with four long faces and open ends, half as wide as `x`, half as high as `y`.
void bar(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& x, const Vec3& y, const Vec3& col);
// A flat iron seen from both sides; `w` is half its width.
void strap(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& w, const Vec3& col);
// A bent flat iron: part of a circle in the plane of u and v, from angle a0 to a1.
void hoop(SimpleMeshData& m, const Vec3& c, const Vec3& u, const Vec3& v, float r, float a0, float a1, int parts, const Vec3& w, const Vec3& col);
// Lettering in strokes, centred on c, read by somebody `out` points at.
void letters(SimpleMeshData& m, const char* text, const Vec3& c, const Vec3& out, float high, const Vec3& col);
float lettersWide(const char* text, float high);
// A row of iron uprights with rails, a to b at the foot, `high` tall. Slopes too.
void railing(Kit& k, const Vec3& a, const Vec3& b, float high, float every, const Vec3& col);
// The same as something to lean on: boxes that follow a slope in short steps.
void railingSolid(Kit& k, const Vec3& a, const Vec3& b, float high);
void streetSign(int street, char* out, int n);         // "14TH STREET"

void layViaduct(const Plan& plan, Kit& k);
void layTrack(const Plan& plan, Kit& k);
void layStation(const StationPlan& s, const Plan& plan, Kit& k);

}} // namespace pm::nyel
