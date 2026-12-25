// city_animals_things.cpp - every animal's pieces: sound geometry, legs that reach, and a
// picture of each kind standing, going and flying.
//   bash build_ny/part.sh city_animals_things src/world/NyAnimals*.cpp src/world/NyEventThings.cpp ...
//   city_animals_things.exe pictures      -> build_ny/ev/animal_K.bmp
#include "ny_view.h"
#include "../src/world/NyAnimals.h"
#include "../src/world/NyHarbourKit.h"
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

AnimalPose standing(AnimalKind k, int look, const Vec3& at, float yaw, float step) {
    const AnimalShape& s = animalShape(k, look);
    AnimalPose p;
    p.kind = k; p.look = look;
    p.body = nykit::pose(at + Vec3(0, s.stand, 0), yaw, isBird(k) ? s.pitch : 0);
    p.headPitch = isBird(k) ? -s.pitch : 0;
    const Vec3 f = nykit::heading(yaw), r = cross(Vec3(0, 1, 0), f);
    for (int i = 0; i < 4; ++i) {
        const Vec3& o = s.foot[i >> 1];
        const float ahead = step * ((i == 0 || i == 3) ? 1.0f : -1.0f);
        p.foot[i] = at + r * (o.x * (i & 1 ? -1.0f : 1.0f)) + f * (o.z + ahead) + Vec3(0, ahead < 0 && step > 0 ? s.stand * .12f : 0, 0);
    }
    return p;
}
AnimalPose flying(AnimalKind k, int look, const Vec3& at, float yaw, float wing, float tip) {
    AnimalPose p;
    p.kind = k; p.look = look; p.body = nykit::pose(at, yaw, .1f); p.spread = 1; p.wing = wing; p.tip = tip; p.legs = false;
    return p;
}
void bake(const NyAnimals& a, std::vector<NyPart>& out) {
    NyPart q;
    for (const NyModel& m : a.models) for (const Mat4& at : m.at) nykit::append(q, m.part, at);
    out.push_back(std::move(q));
}
}

int main(int argc, char**) {
    NyAnimals all;
    int bad = 0, unranged = 0;
    size_t tris = 0, dear = 0;
    for (const NyModel& m : all.models) {
        const std::vector<NyPart> one(1, m.part);
        const NyFaults f = nyCheck(one, false);
        if (f.all()) { std::printf("  piece %d: nan %d tint %d twisted %d wide %d\n", (int)(&m - all.models.data()), f.nan, f.tint, f.twisted, f.wide); ++bad; }
        unranged += m.part.range <= 0;
        tris += f.tris;
    }
    check(bad == 0, "every piece's geometry is sound");
    check(unranged == 0, "every piece has a distance beyond which it is not drawn");
    double worstJoin = 0;
    for (int k = 0; k < kAnimalKinds; ++k)
        for (int l = 0; l < animalLooks((AnimalKind)k); ++l) {
            all.clear();
            all.add(standing((AnimalKind)k, l, Vec3(), 0, 0));
            size_t n = 0;
            for (const NyModel& m : all.models) if (!m.at.empty()) n += m.part.tris() * m.at.size();
            dear = std::max(dear, n);
            const AnimalShape& s = animalShape((AnimalKind)k, l);
            // The legs are as long as they have to be: neither stretched nor folded double.
            for (int i = 0; i < 2; ++i) {
                const float d = length(Vec3(s.hip[i].x - s.foot[i].x, s.stand + s.hip[i].y - s.ankle, s.hip[i].z - s.foot[i].z));
                worstJoin = std::max(worstJoin, (double)(d / (s.thigh[i] + s.shank[i])));
            }
        }
    std::printf("%zu pieces, %zu triangles, the dearest animal %zu\n", all.models.size(), tris, dear);
    check(dear < 3000, "no animal is dear");
    check(worstJoin < 1.02 && worstJoin > .7, "legs reach the ground without stretching");
    const Vec3 knee = animalKnee(Vec3(0, 1, 0), Vec3(), .6f, .6f, Vec3(0, 0, -1));
    check(std::fabs(length(knee - Vec3(0, 1, 0)) - .6f) < 1e-4f && std::fabs(length(knee) - .6f) < 1e-4f && knee.z < 0, "a knee keeps its lengths and bends the right way");
    if (argc > 1)
        for (int k = 0; k < kAnimalKinds; ++k) {
            const AnimalKind kind = (AnimalKind)k;
            all.clear();
            const AnimalShape& s = animalShape(kind, 0);
            const float w = s.length * 1.25f;
            float x = 0;
            for (int l = 0; l < animalLooks(kind); ++l) {
                all.add(standing(kind, l, Vec3(x, 0, 0), HALF_PI + .5f, 0)); x += w;
                all.add(standing(kind, l, Vec3(x, 0, 0), PI - .5f, s.length * .12f)); x += w * .8f;
            }
            if (isBird(kind)) { const float up = s.high + s.wingIn; x += s.wingIn; all.add(flying(kind, 0, Vec3(x, up, 0), PI - .4f, .7f, .2f)); x += (s.wingIn + s.wingOut) * 1.6f; all.add(flying(kind, animalLooks(kind) - 1, Vec3(x, up, 0), .5f, -.4f, -.25f)); x += w; }
            else if (kind == AnimalKind::Rat) { all.add(AnimalThing::Hole, nykit::pose(Vec3(x, 0, .3f), PI)); all.add(AnimalThing::Crumbs, nykit::pose(Vec3(x * .5f, 0, -.3f), 0, 0, 0, .3f)); all.add(AnimalThing::Bowl, nykit::pose(Vec3(x * .2f, 0, -.4f), 0)); }
            std::vector<NyPart> parts;
            bake(all, parts);
            nymesh::box(parts[0].of(NySkin::Pavement), Vec3(.5f * x - .5f * w, -.05f, 0), Vec3(.7f * x, .05f, 1.5f * w), Vec3(.30f, .30f, .30f));
            char file[64];
            std::snprintf(file, 64, "build_ny/ev/animal_%d.bmp", k);
            const Vec3 mid(.5f * (x - w), s.high * (isBird(kind) ? 1.0f : .45f), 0);
            nyPicture(parts, mid + Vec3(0, .28f * x, -.72f * x), mid, 50.0f, file);
        }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
