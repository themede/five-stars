// Caps, vests, belts, helmets, boots. See CityPoliceKit.h. No town's badge: a plain shield, a plain cross.
#include "CityPoliceKit.h"
#include <cmath>

namespace pm {
using namespace nymesh;
namespace policekit {

void skin(SimpleMeshData& m, const std::vector<Hoop>& s, const Vec3& col, int n, bool ends, float from, float to) {
    const bool round = to - from > TWO_PI - .01f;
    auto on = [&](const Hoop& h, int j) {
        const float a = from + (to - from) * (float)j / (float)n;
        const Vec3 p(std::sin(a) * h.x, 0, std::cos(a) * h.z);
        return h.c + Vec3(p.x, -p.z * std::sin(h.roll), p.z * std::cos(h.roll));
    };
    for (size_t i = 0; i + 1 < s.size(); ++i) for (int j = 0; j < n; ++j) {
        const Vec3 a = on(s[i], j), b = on(s[i], j + 1), c = on(s[i + 1], j + 1), d = on(s[i + 1], j);
        // Outside is away from the middle line, and up or down where the skin is flat.
        Vec3 out = cross(b - a, d - a) + cross(d - c, b - c);
        const Vec3 away = (a + b + c + d) * .25f - (s[i].c + s[i + 1].c) * .5f, axis = s[i + 1].c - s[i].c;
        const bool flat = std::fabs(s[i].x - s[i + 1].x) > 2.0f * std::fabs(axis.y);
        if (dot(out, flat ? Vec3(0, s[i].x > s[i + 1].x ? 1.0f : -1.0f, 0) * (axis.y < -1e-4f ? -1.0f : 1.0f) : away) < 0.0f) out = -out;
        facing(m, normalizeSafe(out, Vec3(0, 1, 0)), a, b, c, d, col);
        if (!round) facing(m, normalizeSafe(-out, Vec3(0, 1, 0)), a, b, c, d, col * .8f);       // an open one is seen from within
    }
    if (ends && round) for (int e = 0; e < 2; ++e) {
        const Hoop& h = e ? s.back() : s.front();
        const Vec3 out = normalizeSafe(e ? s.back().c - s[s.size() - 2].c : s.front().c - s[1].c, Vec3(0, e ? 1.0f : -1.0f, 0));
        for (int j = 0; j < n; ++j) tri(m, out, h.c, on(h, j), on(h, j + 1), col);
    }
}

namespace {
const Vec3 kNavy(.018f, .025f, .055f), kBlack(.018f, .018f, .020f), kBrass(.62f, .44f, .14f), kSilver(.55f, .56f, .58f), kLime(.46f, .66f, .05f), kReflex(.72f, .73f, .74f),
           kWhite(.72f, .72f, .70f), kOrange(.70f, .22f, .03f), kRed(.48f, .035f, .03f), kTan(.34f, .24f, .12f);

// The crown wide and a little up in front, the band, the peak over the eyes.
void cap(SimpleMeshData& m, const Vec3& cloth, const Vec3& band, bool badge) {
    skin(m, { { Vec3(0, .108f, -.012f), .097f, .118f }, { Vec3(0, .150f, -.010f), .099f, .120f } }, band, 18, false);
    skin(m, { { Vec3(0, .150f, -.010f), .099f, .120f }, { Vec3(0, .182f, -.004f), .132f, .150f, -.10f }, { Vec3(0, .200f, 0), .128f, .146f, -.12f }, { Vec3(0, .208f, 0), .060f, .070f, -.12f } }, cloth, 18);
    for (int i = -4; i < 4; ++i) {                          // a peak of black lacquer, curved down at its sides
        auto at = [&](int k, bool out_) { const float a = (float)k * .20f; const float r = out_ ? .188f : .118f; return Vec3(std::sin(a) * (out_ ? .128f : .098f), .118f - (out_ ? .030f : .004f) - .012f * a * a, std::cos(a) * r - .010f); };
        facing(m, Vec3(0, 1, .4f), at(i, false), at(i + 1, false), at(i + 1, true), at(i, true), kBlack);
        facing(m, Vec3(0, -1, -.2f), at(i, false), at(i + 1, false), at(i + 1, true), at(i, true), kBlack * .8f);
    }
    if (badge) { ball(m, Vec3(0, .168f, .137f), Vec3(.017f, .020f, .006f), kBrass, 5, 8); beam(m, Vec3(-.085f, .121f, .064f), Vec3(.085f, .121f, .064f), .0025f, kBrass); }
}
// Over the chest from the shoulders to the hips, front and back, bands round and down.
void vest(NyPart& p, const Vec3& cloth, const Vec3& band, bool braces) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const std::vector<Hoop> body = { { Vec3(0, -.315f, .000f), .186f, .148f }, { Vec3(0, -.20f, .002f), .186f, .148f }, { Vec3(0, -.08f, .006f), .199f, .154f }, { Vec3(0, .02f, .005f), .201f, .150f }, { Vec3(0, .075f, -.002f), .168f, .134f } };
    skin(m, body, cloth, 22, false);
    // The shoulders: two straps over the top.
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 way[] = { Vec3(e * .098f, .060f, .134f), Vec3(e * .098f, .125f, .086f), Vec3(e * .098f, .150f, .005f), Vec3(e * .098f, .125f, -.092f), Vec3(e * .098f, .055f, -.138f) };
        for (int i = 0; i < 4; ++i) { const Vec3 d = way[i + 1] - way[i], n = normalize(cross(d, Vec3(1, 0, 0))) * -1.0f, x(.046f, 0, 0); facing(m, n.y < -.2f ? -n : n, way[i] - x, way[i] + x, way[i + 1] + x, way[i + 1] - x, cloth); }
    }
    for (float y : braces ? std::vector<float>{ -.25f, -.13f } : std::vector<float>{ -.19f }) {
        const float k = y < -.2f ? .189f : .197f;
        skin(p.of(NySkin::Metal), { { Vec3(0, y - .024f, .003f), k, .1545f }, { Vec3(0, y + .024f, .004f), k + .001f, .156f } }, band, 22, false);
    }
    if (braces) for (float e : { -1.0f, 1.0f }) for (float z : { 1.0f, -1.0f }) block(p.of(NySkin::Metal), Vec3(e * .098f, -.03f, z * .1415f + .003f), Vec3(.021f, 0, 0), Vec3(0, .085f, 0), Vec3(0, 0, .004f), band);
    beam(m, Vec3(0, -.315f, .1505f), Vec3(0, .05f, .1505f), .003f, cloth * .5f);
}
void helmet(NyPart& p, const Vec3& shell, const Vec3& front) {
    // A long tail behind, ribs over the crown, a leather plate in front.
    SimpleMeshData& m = p.of(NySkin::Metal);
    skin(m, { { Vec3(0, .070f, -.012f), .112f, .134f }, { Vec3(0, .125f, -.012f), .110f, .130f }, { Vec3(0, .175f, -.010f), .088f, .104f }, { Vec3(0, .210f, -.008f), .046f, .056f }, { Vec3(0, .216f, -.008f), .010f, .012f } }, shell, 18);
    skin(m, { { Vec3(0, .070f, -.012f), .108f, .130f }, { Vec3(0, .056f, -.040f), .148f, .200f, .16f } }, shell, 18, false);
    skin(m, { { Vec3(0, .052f, -.040f), .148f, .200f, .16f }, { Vec3(0, .066f, -.012f), .108f, .130f } }, shell * .6f, 18, false);
    for (int i = 0; i < 4; ++i) { const float a = (float)i * PI / 4.0f; const Vec3 d(std::sin(a) * .096f, 0, std::cos(a) * .114f); for (float s : { -1.0f, 1.0f }) beam(m, Vec3(0, .216f, -.008f), Vec3(0, .160f, -.010f) + d * s, .005f, shell * .8f); }
    block(p.of(NySkin::Wood), Vec3(0, .150f, .128f), Vec3(.034f, 0, 0), Vec3(0, .045f, -.014f), Vec3(0, .002f, .004f), front);
    beam(p.of(NySkin::Plaster), Vec3(-.013f, .150f, .134f), Vec3(.013f, .150f, .134f), .006f, kBlack);
}
void band(NyPart& p, float y, float x, float z, float zc, float high, const Vec3& a, const Vec3& b) {
    skin(p.of(NySkin::Plaster), { { Vec3(0, y - high, zc), x, z }, { Vec3(0, y + high, zc), x, z } }, a, 12, false);
    skin(p.of(NySkin::Metal), { { Vec3(0, y - high * .45f, zc), x + .0025f, z + .0025f }, { Vec3(0, y + high * .45f, zc), x + .0025f, z + .0025f } }, b, 12, false);
}
}

void wear(std::vector<NyModel>& all) {
    typedef PoliceThing T;
    auto of = [&](T t, float range) -> NyPart& { NyPart& p = all[(size_t)t].part; p.range = range; return p; };
    // ---- on the head: from the joint of the skull, whose crown is .20 above it ----
    cap(of(T::Cap, 70).of(NySkin::Plaster), kNavy, kBlack, true);
    cap(of(T::CapWhite, 70).of(NySkin::Plaster), kWhite, kBlack, true);
    cap(of(T::WardenCap, 70).of(NySkin::Plaster), Vec3(.28f, .04f, .06f), kWhite, false);
    { NyPart& p = of(T::RideHelmet, 70); SimpleMeshData& m = p.of(NySkin::Metal);
      skin(m, { { Vec3(0, .060f, -.012f), .108f, .132f }, { Vec3(0, .130f, -.012f), .108f, .130f }, { Vec3(0, .185f, -.010f), .080f, .098f }, { Vec3(0, .212f, -.008f), .030f, .038f }, { Vec3(0, .214f, -.008f), .006f, .008f } }, kNavy, 18);
      block(m, Vec3(0, .082f, .142f), Vec3(.070f, 0, 0), Vec3(0, .003f, .010f), Vec3(0, -.010f, .034f), kBlack);
      for (float e : { -1.0f, 1.0f }) beam(m, Vec3(e * .098f, .065f, .02f), Vec3(e * .040f, -.082f, .070f), .005f, kBlack);
      ball(m, Vec3(0, .130f, .119f), Vec3(.017f, .020f, .006f), kBrass, 5, 8); }
    helmet(of(T::FireHelmet, 70), kBlack * 1.6f, kTan * .8f); helmet(of(T::FireHelmetChief, 70), kWhite, kRed);
    { SimpleMeshData& m = of(T::KnitCap, 60).of(NySkin::Plaster);
      skin(m, { { Vec3(0, .070f, -.012f), .093f, .117f }, { Vec3(0, .108f, -.012f), .095f, .119f } }, Vec3(.10f, .10f, .12f), 14, false);
      skin(m, { { Vec3(0, .108f, -.012f), .090f, .115f }, { Vec3(0, .165f, -.014f), .080f, .102f }, { Vec3(0, .205f, -.012f), .046f, .060f }, { Vec3(0, .216f, -.012f), .008f, .010f } }, Vec3(.13f, .13f, .155f), 14); }
    // ---- on the chest ----
    { SimpleMeshData& m = of(T::Badge, 35).of(NySkin::Metal);               // a shield over the heart, a name below the other shoulder
      const Vec3 c(-.082f, .020f, .140f);
      const Vec3 rim[] = { { -.017f, .022f, 0 }, { .017f, .022f, 0 }, { .019f, 0, 0 }, { 0, -.026f, 0 }, { -.019f, 0, 0 } };
      for (int i = 0; i < 5; ++i) tri(m, Vec3(0, 0, 1), c + Vec3(0, 0, .007f), c + rim[i], c + rim[(i + 1) % 5], kBrass);
      block(m, Vec3(.082f, .028f, .139f), Vec3(.030f, 0, 0), Vec3(0, .006f, 0), Vec3(0, 0, .003f), kSilver);
      for (int i = 0; i < 4; ++i) ball(m, Vec3(0, .03f - .07f * (float)i, .1455f), Vec3(.006f, .006f, .003f), kSilver, 3, 6); }
    { SimpleMeshData& m = of(T::RadioMic, 35).of(NySkin::Plaster);
      block(m, Vec3(-.118f, .082f, .118f), Vec3(.019f, 0, 0), Vec3(0, .028f, -.008f), Vec3(0, .003f, .012f), kBlack);
      const Vec3 w[] = { Vec3(-.118f, .055f, .126f), Vec3(-.150f, -.03f, .125f), Vec3(-.165f, -.14f, .095f), Vec3(-.172f, -.27f, .060f) };
      for (int i = 0; i < 3; ++i) rod(m, w[i], w[i + 1], .0035f, .0035f, kBlack, 5); }
    vest(of(T::VestHi, 90), kLime, kReflex, true);
    vest(of(T::VestBlue, 70), kNavy * 1.25f, kNavy * .7f, false);
    vest(of(T::VestMedic, 80), Vec3(.03f, .16f, .13f), kReflex, true);
    { NyPart& p = of(T::MedicPack, 60);                                      // on the back, a white cross on green
      box(p.of(NySkin::Plaster), Vec3(0, -.09f, -.225f), Vec3(.14f, .19f, .075f), Vec3(.03f, .16f, .13f));
      box(p.of(NySkin::Plaster), Vec3(0, -.17f, -.31f), Vec3(.11f, .08f, .020f), Vec3(.025f, .12f, .10f));
      box(p.of(NySkin::Metal), Vec3(0, -.01f, -.302f), Vec3(.045f, .015f, .004f), kWhite); box(p.of(NySkin::Metal), Vec3(0, -.01f, -.302f), Vec3(.015f, .045f, .004f), kWhite); }
    { NyPart& p = of(T::CoatFront, 80);                                      // a turnout coat: heavy, tan, banded
      skin(p.of(NySkin::Plaster), { { Vec3(0, -.36f, .000f), .205f, .172f }, { Vec3(0, -.20f, .002f), .200f, .164f }, { Vec3(0, -.05f, .005f), .206f, .164f }, { Vec3(0, .04f, .003f), .200f, .152f }, { Vec3(0, .115f, -.008f), .118f, .104f }, { Vec3(0, .165f, -.014f), .088f, .092f } }, kTan, 22, false);
      for (float y : { -.27f, -.03f }) { const float k = y < -.1f ? .2045f : .2085f; skin(p.of(NySkin::Plaster), { { Vec3(0, y - .035f, .003f), k, .169f }, { Vec3(0, y + .035f, .004f), k, .167f } }, kLime, 22, false); skin(p.of(NySkin::Metal), { { Vec3(0, y - .014f, .003f), k + .002f, .1712f }, { Vec3(0, y + .014f, .004f), k + .002f, .1705f } }, kReflex, 22, false); }
      for (int i = 0; i < 4; ++i) box(p.of(NySkin::Metal), Vec3(.012f, .05f - .11f * (float)i, .170f - (i == 0 ? .012f : 0.0f)), Vec3(.028f, .009f, .006f), kSilver * .7f); }
    { NyPart& p = of(T::AirBottle, 80);
      rod(p.of(NySkin::Metal), Vec3(0, -.32f, -.235f), Vec3(0, .06f, -.235f), .066f, .066f, Vec3(.60f, .46f, .05f), 12); ball(p.of(NySkin::Metal), Vec3(0, .06f, -.235f), Vec3(.066f, .045f, .066f), Vec3(.60f, .46f, .05f), 5, 12);
      rod(p.of(NySkin::Metal), Vec3(0, -.36f, -.235f), Vec3(0, -.31f, -.235f), .022f, .030f, kSilver, 8); box(p.of(NySkin::Plaster), Vec3(0, -.12f, -.172f), Vec3(.10f, .17f, .012f), kBlack);
      for (float e : { -1.0f, 1.0f }) { block(p.of(NySkin::Plaster), Vec3(e * .115f, .008f, .162f), Vec3(.018f, 0, 0), Vec3(0, .10f, -.006f), Vec3(0, 0, .004f), kBlack); } }
    // ---- round the hips ----
    { NyPart& p = of(T::Belt, 60); SimpleMeshData& m = p.of(NySkin::Plaster);
      skin(m, { { Vec3(0, .040f, 0), .180f, .138f }, { Vec3(0, .088f, .001f), .180f, .139f } }, kBlack, 20, false);
      box(p.of(NySkin::Metal), Vec3(0, .064f, .142f), Vec3(.024f, .019f, .004f), kBrass);
      block(m, Vec3(.200f, -.005f, -.010f), Vec3(.017f, .002f, 0), Vec3(-.004f, .080f, 0), Vec3(0, 0, .036f), kBlack * 1.3f);         // the stunner's holster
      block(m, Vec3(-.196f, .050f, .010f), Vec3(.016f, 0, 0), Vec3(0, .050f, 0), Vec3(0, 0, .026f), kBlack * 1.5f);                   // the radio
      rod(m, Vec3(-.196f, .098f, -.006f), Vec3(-.200f, .175f, -.010f), .004f, .003f, kBlack, 5);
      for (float x : { -.075f, .080f }) box(m, Vec3(x, .055f, -.150f), Vec3(.030f, .032f, .014f), kBlack * 1.4f);
      box(m, Vec3(-.098f, .058f, .130f), Vec3(.022f, .030f, .013f), kBlack * 1.4f); }
    { NyPart& p = of(T::CoatSkirt, 80);
      skin(p.of(NySkin::Plaster), { { Vec3(0, -.24f, .000f), .232f, .188f }, { Vec3(0, -.05f, 0), .215f, .172f }, { Vec3(0, .10f, 0), .200f, .162f } }, kTan, 22, false);
      skin(p.of(NySkin::Plaster), { { Vec3(0, -.205f, 0), .2325f, .189f }, { Vec3(0, -.135f, 0), .2265f, .183f } }, kLime, 22, false); skin(p.of(NySkin::Metal), { { Vec3(0, -.184f, 0), .2335f, .190f }, { Vec3(0, -.156f, 0), .2310f, .1875f } }, kReflex, 22, false); }
    // ---- arms and legs ----
    band(of(T::StripeUp, 60), -.16f, .079f, .087f, .001f, .030f, kLime, kReflex);
    band(of(T::StripeLow, 60), -.17f, .068f, .071f, .001f, .026f, kLime, kReflex);
    band(of(T::LegStripe, 60), -.17f, .083f, .094f, -.010f, .028f, kLime, kReflex);
    { SimpleMeshData& m = of(T::Chevron, 30).of(NySkin::Metal);              // three of them, outside on both arms
      for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) for (float z : { -1.0f, 1.0f }) beam(m, Vec3(e * .074f, -.105f - .020f * (float)i, 0), Vec3(e * .069f, -.130f - .020f * (float)i, z * .032f), .0045f, kBrass); }
    { SimpleMeshData& m = of(T::Toecap, 40).of(NySkin::Plaster);             // on the toes, which bend by themselves
      skin(m, { { Vec3(0, -.023f, .035f), .061f, .083f }, { Vec3(0, .012f, .033f), .060f, .080f }, { Vec3(0, .040f, .020f), .050f, .060f }, { Vec3(0, .050f, .010f), .028f, .034f } }, kBlack, 14); skin(m, { { Vec3(0, -.025f, .035f), .064f, .087f }, { Vec3(0, -.009f, .035f), .064f, .087f } }, kBlack * .55f, 14); }
    { SimpleMeshData& m = of(T::Boot, 40).of(NySkin::Plaster);               // from the ankle's joint, .09 over the ground
      skin(m, { { Vec3(0, -.086f, .034f), .060f, .122f }, { Vec3(0, -.060f, .034f), .062f, .122f }, { Vec3(0, -.020f, .020f), .060f, .102f }, { Vec3(0, .030f, -.004f), .066f, .080f }, { Vec3(0, .100f, -.010f), .078f, .092f } }, kBlack, 14);
      skin(m, { { Vec3(0, -.090f, .034f), .064f, .127f }, { Vec3(0, -.074f, .034f), .064f, .127f } }, kBlack * .55f, 14); }
}
}

} // namespace pm
