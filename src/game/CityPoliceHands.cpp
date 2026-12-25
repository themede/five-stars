// What they hold, put down and leave behind. See CityPoliceKit.h.
#include "CityPoliceKit.h"
#include <cmath>

namespace pm {
using namespace nymesh;
namespace policekit {
namespace { const Vec3 kBlack(.020f, .020f, .022f), kSteel(.45f, .46f, .48f), kWhite(.72f, .72f, .70f), kGreen(.03f, .20f, .13f), kYellow(.66f, .50f, .05f); }

void hands(std::vector<NyModel>& all) {
    typedef PoliceThing T;
    auto of = [&](T t, float range) -> NyPart& { NyPart& p = all[(size_t)t].part; p.range = range; return p; };
    { NyPart& p = of(T::Torch, 45);
      rod(p.of(NySkin::Metal), Vec3(0, 0, -.09f), Vec3(0, 0, .10f), .016f, .016f, kBlack, 10); rod(p.of(NySkin::Metal), Vec3(0, 0, .10f), Vec3(0, 0, .155f), .017f, .027f, kBlack, 12);
      ball(p.glow, Vec3(0, 0, .155f), Vec3(.022f, .022f, .006f), Vec3(1, .95f, .82f), 4, 12); p.lit = true; }
    { NyPart& p = of(T::Stunner, 45); SimpleMeshData& m = p.of(NySkin::Plaster);        // yellow, so that nobody takes it for the other thing
      block(m, Vec3(0, .055f, .055f), Vec3(.017f, 0, 0), Vec3(0, .021f, 0), Vec3(0, 0, .085f), kYellow); block(m, Vec3(0, .002f, -.012f), Vec3(.014f, 0, 0), Vec3(0, .050f, .012f), Vec3(0, -.004f, .020f), kBlack);
      block(m, Vec3(0, .055f, .147f), Vec3(.019f, 0, 0), Vec3(0, .023f, 0), Vec3(0, 0, .010f), kBlack); beam(m, Vec3(0, .020f, .025f), Vec3(0, .020f, .055f), .003f, kBlack); }
    { NyPart& p = of(T::Pad, 30); SimpleMeshData& m = p.of(NySkin::Plaster); box(m, Vec3(0, 0, 0), Vec3(.044f, .005f, .070f), Vec3(.05f, .06f, .10f)); box(m, Vec3(0, .007f, -.004f), Vec3(.040f, .003f, .062f), kWhite);
      for (int i = 0; i < 6; ++i) box(m, Vec3(-.004f, .0104f, -.045f + .015f * (float)i), Vec3(.030f - .004f * (float)(i % 3), .0004f, .0012f), Vec3(.10f, .12f, .30f)); }
    rod(of(T::Pen, 20).of(NySkin::Plaster), Vec3(0, 0, 0), Vec3(0, .135f, 0), .0028f, .0045f, Vec3(.03f, .06f, .25f), 6);
    { SimpleMeshData& m = of(T::Cuffs, 25).of(NySkin::Metal);
      for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12; beam(m, Vec3(e * .050f + std::cos(a) * .036f, 0, std::sin(a) * .036f), Vec3(e * .050f + std::cos(b) * .036f, 0, std::sin(b) * .036f), .005f, kSteel); }
      beam(m, Vec3(-.016f, 0, 0), Vec3(.016f, 0, 0), .004f, kSteel); }
    { NyPart& p = of(T::Case, 60); SimpleMeshData& m = p.of(NySkin::Plaster);            // stands on the ground; the grip is .305 up
      box(m, Vec3(0, .135f, 0), Vec3(.085f, .135f, .205f), Vec3(.60f, .17f, .03f)); box(m, Vec3(0, .135f, 0), Vec3(.0855f, .008f, .2055f), kBlack);
      for (float e : { -1.0f, 1.0f }) { box(p.of(NySkin::Metal), Vec3(e * .0865f, .150f, 0), Vec3(.0015f, .018f, .055f), kWhite); box(p.of(NySkin::Metal), Vec3(e * .0865f, .150f, 0), Vec3(.0015f, .055f, .018f), kWhite); beam(m, Vec3(0, .27f, e * .055f), Vec3(0, .305f, e * .045f), .007f, kBlack); }
      rod(m, Vec3(0, .305f, -.052f), Vec3(0, .305f, .052f), .010f, .010f, kBlack, 7); }
    { NyPart& p = of(T::Litter, 80);                                        // the bed under whoever lies on it: his back is at the origin
      box(p.of(NySkin::Plaster), Vec3(0, -.030f, 0), Vec3(.245f, .022f, .96f), Vec3(.58f, .30f, .04f)); box(p.of(NySkin::Plaster), Vec3(0, .02f, -.78f), Vec3(.17f, .030f, .13f), kWhite);
      for (float e : { -1.0f, 1.0f }) { rod(p.of(NySkin::Metal), Vec3(e * .27f, -.035f, -1.34f), Vec3(e * .27f, -.035f, 1.34f), .015f, .015f, kSteel, 8); for (float z : { -1.27f, 1.27f }) rod(p.of(NySkin::Plaster), Vec3(e * .27f, -.035f, z - .07f), Vec3(e * .27f, -.035f, z + .07f), .019f, .019f, kBlack, 8); }
      for (float z : { -.30f, .38f }) { box(p.of(NySkin::Plaster), Vec3(0, .235f, z), Vec3(.21f, .006f, .024f), kBlack); for (float e : { -1.0f, 1.0f }) beam(p.of(NySkin::Plaster), Vec3(e * .245f, -.02f, z), Vec3(e * .205f, .235f, z), .010f, kBlack); } }
    for (float z : { -.8f, .8f }) for (float e : { -1.0f, 1.0f }) { NyPart& p = of(T::LitterLegs, 60); rod(p.of(NySkin::Metal), Vec3(e * .26f, .76f, z), Vec3(e * .22f, .06f, z), .012f, .012f, kSteel, 7); ball(p.of(NySkin::Plaster), Vec3(e * .22f, .05f, z), Vec3(.018f, .05f, .05f), kBlack, 5, 8); }
    { SimpleMeshData& m = of(T::Blanket, 50).of(NySkin::Plaster);            // thrown over somebody, his hips at the origin, his feet along +z
      const float h[7] = { .02f, .30f, .36f, .28f, .24f, .16f, .02f }, w[7] = { .42f, .40f, .38f, .34f, .32f, .30f, .32f };
      for (int i = 0; i < 6; ++i) for (int j = 0; j < 8; ++j) {
          auto at = [&](int a, int b) { const float u = (float)b / 8.0f * 2.0f - 1.0f; return Vec3(-.12f + u * w[a] * 1.15f, .012f + h[a] * std::sqrt(std::max(0.0f, 1.0f - u * u)) + .012f * (float)((a * 5 + b * 3) % 3), -.34f + .21f * (float)a); };
          const Vec3 a = at(i, j), b = at(i, j + 1), c = at(i + 1, j + 1), d = at(i + 1, j); Vec3 n = cross(b - a, d - a); if (n.y < 0) n = -n;
          facing(m, normalizeSafe(n, Vec3(0, 1, 0)), a, b, c, d, i % 3 == 1 ? Vec3(.17f, .15f, .13f) : Vec3(.23f, .22f, .20f)); } }
    { SimpleMeshData& m = of(T::Wrench, 45).of(NySkin::Metal); rod(m, Vec3(0, 0, -.10f), Vec3(0, 0, .26f), .011f, .011f, kSteel, 7); block(m, Vec3(0, 0, .29f), Vec3(.030f, 0, 0), Vec3(0, .008f, 0), Vec3(0, 0, .035f), kSteel); }
    { NyPart& p = of(T::Hook, 60);                                          // a pole with a claw, held where it balances
      rod(p.of(NySkin::Wood), Vec3(0, -.70f, 0), Vec3(0, .80f, 0), .017f, .017f, Vec3(.42f, .30f, .12f), 8); rod(p.of(NySkin::Metal), Vec3(0, .80f, 0), Vec3(0, .98f, 0), .014f, .004f, kSteel, 7); rod(p.of(NySkin::Metal), Vec3(0, .85f, 0), Vec3(0, .82f, .10f), .009f, .003f, kSteel, 6); }
    { SimpleMeshData& m = of(T::Notice, 35).of(NySkin::Plaster); const Vec3 x(.045f, 0, 0), z = normalize(Vec3(0, -.55f, .85f)) * .075f; facing(m, Vec3(0, .85f, .5f), -x - z, x - z, x + z, z - x, Vec3(.74f, .60f, .12f)); facing(m, Vec3(0, .85f, .5f), -x * .8f + Vec3(0, .002f, .001f), x * .8f + Vec3(0, .002f, .001f), x * .8f + z * .8f + Vec3(0, .002f, .001f), z * .8f - x * .8f + Vec3(0, .002f, .001f), kWhite); }
    { NyPart& p = of(T::Drip, 40); rod(p.of(NySkin::Metal), Vec3(0, 0, 0), Vec3(0, 1.45f, 0), .009f, .009f, kSteel, 6); ball(p.of(NySkin::Plaster), Vec3(.05f, 1.33f, 0), Vec3(.040f, .070f, .014f), kWhite, 5, 8); }
    { SimpleMeshData& m = of(T::Mask, 25).of(NySkin::Plaster); ball(m, Vec3(0, 0, .02f), Vec3(.040f, .050f, .035f), Vec3(.35f, .48f, .46f), 5, 9); rod(m, Vec3(0, -.03f, .04f), Vec3(0, -.10f, .06f), .009f, .009f, kGreen, 6); }
    { SimpleMeshData& m = of(T::HoseKey, 60).of(NySkin::Metal); rod(m, Vec3(-.24f, 0, 0), Vec3(.24f, 0, 0), .013f, .013f, Vec3(.40f, .04f, .03f), 8); rod(m, Vec3(0, 0, 0), Vec3(0, -.16f, 0), .016f, .022f, kSteel, 8); }
    { SimpleMeshData& m = of(T::Cutter, 45).of(NySkin::Metal); for (float e : { -1.0f, 1.0f }) { rod(m, Vec3(e * .05f, 0, -.42f), Vec3(e * .012f, 0, .10f), .013f, .013f, Vec3(.42f, .05f, .04f), 7); rod(m, Vec3(e * .012f, 0, .10f), Vec3(0, 0, .22f), .016f, .006f, kSteel, 6); } }
    { NyPart& p = of(T::Loot, 60); SimpleMeshData& m = p.of(NySkin::Plaster);            // a bag that is somebody else's: hangs from the fist
      skin(m, { { Vec3(0, -.42f, 0), .060f, .130f }, { Vec3(0, -.36f, 0), .075f, .150f }, { Vec3(0, -.24f, 0), .062f, .135f }, { Vec3(0, -.18f, 0), .030f, .115f } }, Vec3(.36f, .13f, .10f), 12);
      for (float e : { -1.0f, 1.0f }) beam(m, Vec3(0, -.19f, e * .10f), Vec3(0, 0, e * .015f), .006f, Vec3(.20f, .07f, .05f)); box(p.of(NySkin::Metal), Vec3(0, -.20f, 0), Vec3(.012f, .012f, .018f), Vec3(.60f, .44f, .14f)); }
}
}
PoliceThings::PoliceThings() { models.resize((size_t)kPoliceThings); policekit::wear(models); policekit::hands(models); }

} // namespace pm
