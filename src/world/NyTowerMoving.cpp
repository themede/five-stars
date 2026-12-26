// See NyTowerMoving.h.
#include "NyTowerMoving.h"
#include "NyTowerKit.h"
#include <cmath>

namespace pm {
using namespace nytower;
using namespace nymesh;
namespace {
// The side of a thing that looks along n, its left lower corner at o.
Face looking(const Vec3& o, const Vec3& n, float len) { return { o, cross(n, Vec3(0, 1, 0)), n, len }; }

struct LeafLook { K skin; Vec3 col, trim, handle; };
LeafLook leafLook(TowerDoorLook l) {
    switch (l) {
    case TowerDoorLook::Glazed: return { K::Wood, kWalnut * 1.5f, kWalnut * 1.1f, kBrass };
    case TowerDoorLook::Glass:  return { K::Metal, kSteel * .8f, kSteel * .6f, kChrome };
    case TowerDoorLook::Steel:  return { K::Metal, Vec3(.20f, .24f, .22f), Vec3(.13f, .16f, .15f), kSteel };
    case TowerDoorLook::Hotel:  return { K::Wood, Vec3(.34f, .30f, .22f), kGold, kBrass };
    case TowerDoorLook::Flat:   return { K::Wood, Vec3(.10f, .15f, .12f), Vec3(.07f, .10f, .08f), kBrass };
    case TowerDoorLook::Ward:   return { K::Plaster, kMint * .95f, kSteel, kSteel };
    default:                    return { K::Varnished, kOak, kWalnut, kBrass };
    }
}
struct CabLook { K skin; Vec3 wall, low, trim, floor; bool mirror, panels; };
CabLook cabLook(TowerKind k) {
    switch (k) {
    case TowerKind::Trading: case TowerKind::LawFirm: return { K::Metal, kSteel * .85f, kSteel * .55f, kChrome, kBlack * 2.0f, true, false };
    case TowerKind::GrandHotel: case TowerKind::GrandFlats: return { K::Wood, kWalnut * 1.7f, kWalnut * 1.2f, kGold, kRed * .45f, true, true };
    case TowerKind::CheapHotel: case TowerKind::PlainFlats: return { K::Metal, kSage * 1.1f, kSage * .6f, kIron * 3.0f, kSlate, false, false };
    case TowerKind::Hospital: return { K::Metal, kMint, kSteel * .7f, kSteel, kInstitute * .7f, false, false };
    case TowerKind::Lofts: case TowerKind::Site: return { K::Wood, kOak * .7f, kOak * .5f, kIron * 3.0f, kOak * .4f, false, false };
    default: return { K::Wood, kOak * 1.1f, kWalnut * 1.2f, kBrass, kBottle * .7f, false, true };
    }
}
}

void towerLeaf(TowerDoorLook look, int side, NyPart& out) {
    const LeafLook l = leafLook(look);
    const float t = .5f * kLeafThick, sd = (float)side;
    Mesh &m = out.of(l.skin), &metal = out.of(K::Metal);
    for (int s = 0; s < 2; ++s) {
        const Vec3 n(0, 0, s ? 1.0f : -1.0f);
        // x runs to the right as one looks at it, so the hinge is now at one end and now at the other.
        const Vec3 r = cross(n, Vec3(0, 1, 0));
        const bool hingeLeft = r.x * sd > 0;
        const Face f = looking(Vec3(hingeLeft ? 0 : sd, 0, 0) + n * t, n, 1);
        const float hx = hingeLeft ? .90f : .10f;                // the handle, by the edge that swings
        const Vec3 deep = l.col * .82f;
        auto field = [&](float a, float b, float y0, float y1) {   // a sunk panel with its moulding
            panel(m, f, a, b, y0, y1, .002f, deep);
            for (float q : { a, b - .018f }) bar(m, f, q, q + .018f, y0, y1, 0, .010f, l.trim, kNoFoot);
            for (float q : { y0, y1 - .009f }) bar(m, f, a, b, q, q + .009f, 0, .010f, l.trim);
        };
        switch (look) {
        case TowerDoorLook::Glazed: {
            const std::vector<Gap> gap{ { .13f, .87f, .47f, .93f } };
            holed(m, f, 0, 1, 0, 1, gap, 0, l.col);
            panel(out.of(K::Plaster), f, .13f, .87f, .47f, .93f, -.6f * t, Vec3(.56f, .60f, .57f));       // ground glass
            for (float q : { .12f, .865f }) bar(m, f, q, q + .015f, .47f, .93f, -t, .008f, l.trim);
            for (float q : { .465f, .93f }) bar(m, f, .12f, .88f, q, q + .008f, -t, .008f, l.trim);
            field(.14f, .86f, .10f, .40f);
            break;
        }
        case TowerDoorLook::Glass:
            holed(m, f, 0, 1, 0, 1, { { .05f, .95f, .06f, .965f } }, 0, l.col);
            for (float y : { .47f, .485f }) bar(m, f, .05f, .95f, y, y + .006f, -t, -.6f * t, kPaper);      // so that nobody walks into it
            bar(metal, f, hingeLeft ? .80f : .17f, hingeLeft ? .83f : .20f, .36f, .62f, .03f, .055f, l.handle);
            break;
        case TowerDoorLook::Steel:
            panel(m, f, 0, 1, 0, 1, 0, l.col);
            bar(metal, f, .02f, .98f, .02f, .12f, 0, .004f, kSteel * .7f);
            if (s) bar(metal, f, .08f, .92f, .455f, .475f, .03f, .07f, kRed);                               // pushed from this side
            panel(out.of(K::Metal), f, hingeLeft ? .62f : .24f, hingeLeft ? .76f : .38f, .60f, .82f, .003f, kGlassTint);
            break;
        case TowerDoorLook::Hotel: case TowerDoorLook::Flat:
            panel(m, f, 0, 1, 0, 1, 0, l.col);
            field(.12f, .88f, .09f, .42f);
            field(.12f, .88f, .52f, .93f);
            rod(metal, f.at(.5f, .715f, 0), f.at(.5f, .715f, .006f), .013f, .013f, kBrass, 10);                                            // the spyhole
            break;
        case TowerDoorLook::Ward:
            holed(m, f, 0, 1, 0, 1, { { hingeLeft ? .60f : .22f, hingeLeft ? .78f : .40f, .52f, .86f } }, 0, l.col);
            panel(metal, f, hingeLeft ? .60f : .22f, hingeLeft ? .78f : .40f, .52f, .86f, -.7f * t, kGlassTint * 1.8f);
            bar(metal, f, .02f, .98f, .02f, .17f, 0, .004f, kSteel);
            bar(metal, f, .02f, .98f, .42f, .47f, 0, .005f, kSteel);
            break;
        default:
            panel(m, f, 0, 1, 0, 1, 0, l.col);
            field(.13f, .87f, .08f, .40f);
            field(.13f, .47f, .50f, .92f);
            field(.53f, .87f, .50f, .92f);
            break;
        }
        if (look != TowerDoorLook::Glass) {
            bar(metal, f, hx - .025f, hx + .025f, .43f, .52f, 0, .005f, l.handle * .8f);
            rod(metal, f.at(hx, .48f, 0), f.at(hx, .48f, .05f), .011f, .011f, l.handle, 6);
            rod(metal, f.at(hx, .48f, .05f), f.at(hingeLeft ? hx - .11f : hx + .11f, .48f, .05f), .010f, .009f, l.handle, 6);
        }
    }
    // The edges all round.
    const float a = side > 0 ? 0.0f : -1.0f;
    const Face e = looking(Vec3(a, 0, 0), Vec3(0, 0, -1), 1);
    const float x0 = e.r.x > 0 ? 0.0f : -1.0f;
    crate(m, e, x0, x0 + 1, 0, 1, -t + .0005f, t - .0005f, l.col * .9f, kNoFront | kNoFoot);
}

void towerLeafText(const TowerDoor& d, int side, SimpleMeshData& out) {
    if (!d.label[0]) return;
    const LeafLook l = leafLook(d.look);
    const Vec3 n(0, 0, -1);                                      // read from outside, before the door is pushed
    const Vec3 r = cross(n, Vec3(0, 1, 0));
    const bool hingeLeft = r.x * (float)side > 0;
    const Face f = looking(Vec3(hingeLeft ? 0 : (float)side * d.wide, 0, 0) + n * (.5f * kLeafThick), n, d.wide);
    const std::string t = d.label;
    const bool number = t.size() < 5, dark = d.look == TowerDoorLook::Glazed;
    const float most = number ? .085f : .075f, room = d.wide * (dark ? .66f : .60f), size = std::min(most, room / std::max(.5f, textWidth(t, 1.0f)));
    const float y = (dark ? .72f : number ? .775f : .735f) * d.high;
    if (!dark) {
        const float w = .5f * textWidth(t, size) + .03f;
        bar(out, f, .5f * d.wide - w, .5f * d.wide + w, y - .028f, y + size + .028f, 0, .006f, number ? kBrass : kBlack * 1.4f, 0);
    }
    letters(out, f, .5f * d.wide, y, size, t, dark ? .004f : .010f, dark || number ? kBlack : l.handle * 1.5f, .16f);
}

void towerCab(TowerKind kind, NyPart& out) {
    using namespace towercore;
    const CabLook c = cabLook(kind);
    const float u = kCarV, v = kCarU, h = kCarHigh;               // u along x, v along z: the doors are at +z
    Mesh &m = out.of(c.skin), &metal = out.of(K::Metal), &st = out.of(K::Stone);
    auto quad = [&](Mesh& q, const Vec3& up, float y, float zMost, const Vec3& col) { facing(q, up, Vec3(-u, y, -v), Vec3(u, y, -v), Vec3(u, y, zMost), Vec3(-u, y, zMost), col); };
    quad(st, Vec3(0, 1, 0), 0, v, c.floor);
    facing(metal, Vec3(0, 1, 0), Vec3(-u, .002f, v - .03f), Vec3(u, .002f, v - .03f), Vec3(u, .002f, 1.10f), Vec3(-u, .002f, 1.10f), c.trim * .7f);
    quad(out.of(K::Plaster), Vec3(0, -1, 0), h, v, kCream * .8f);
    const Face back = looking(Vec3(u, 0, -v), Vec3(0, 0, 1), 2 * u), left = looking(Vec3(-u, 0, -v), Vec3(1, 0, 0), 2 * v), right = looking(Vec3(u, 0, v), Vec3(-1, 0, 0), 2 * v), front = looking(Vec3(-u, 0, v), Vec3(0, 0, -1), 2 * u);
    auto dress = [&](const Face& f, bool tall) {
        panel(m, f, 0, f.len, 0, .95f, 0, c.low);
        panel(m, f, 0, f.len, .95f, h, 0, c.wall);
        bar(metal, f, 0, f.len, 0, .10f, 0, .012f, c.trim * .6f, kNoFoot);
        if (c.panels) for (int i = 0; i < 3; ++i) {
            const float w = f.len / 3, a = w * (float)i + .06f, b = w * (float)(i + 1) - .06f;
            for (float q : { a, b - .015f }) bar(m, f, q, q + .015f, 1.10f, 2.25f, 0, .010f, c.trim * .8f);
            for (float q : { 1.10f, 2.235f }) bar(m, f, a, b, q, q + .015f, 0, .010f, c.trim * .8f);
        }
        if (tall) {
            rod(metal, f.at(.08f, .95f, .06f), f.at(f.len - .08f, .95f, .06f), .017f, .017f, c.trim, 7);
            for (float x : { .15f, f.len - .15f }) rod(metal, f.at(x, .95f, 0), f.at(x, .95f, .06f), .010f, .010f, c.trim, 5);
        }
    };
    dress(back, true); dress(left, true); dress(right, true);
    if (c.mirror) { panel(metal, back, .25f, back.len - .25f, 1.10f, 2.2f, .012f, kSteel * 1.1f); }
    // The front: two jambs, a head, and by the right jamb the buttons.
    const float j = u - .5f * kDoorWide;
    const std::vector<Gap> way{ { j, front.len - j, 0, kDoorHigh } };
    holed(m, front, 0, front.len, 0, h, way, 0, c.wall);
    for (float a : { j, front.len - j - .0f }) (void)a;
    for (int s = 0; s < 2; ++s) {
        const Vec3 n(s ? -1.0f : 1.0f, 0, 0);
        const float x = s ? .5f * kDoorWide : -.5f * kDoorWide;
        facing(metal, n, Vec3(x, 0, v), Vec3(x, kDoorHigh, v), Vec3(x, kDoorHigh, v + .05f), Vec3(x, 0, v + .05f), c.trim * .8f);
    }
    bar(metal, front, .06f, j - .05f, 1.0f, 1.62f, 0, .014f, c.trim, 0);
    for (int i = 0; i < 12; ++i) rod(out.glow, front.at(.105f + .065f * (float)(i % 3), 1.10f + .125f * (float)(i / 3), .012f), front.at(.105f + .065f * (float)(i % 3), 1.10f + .125f * (float)(i / 3), .022f), .021f, .021f, kWarm * .35f, 8);
    bar(metal, front, front.len * .5f - .22f, front.len * .5f + .22f, 2.26f, 2.38f, 0, .02f, kBlack, 0);
    // Light: a pan of glass in the ceiling.
    facing(out.glow, Vec3(0, -1, 0), Vec3(-.45f, h - .012f, -.45f), Vec3(.45f, h - .012f, -.45f), Vec3(.45f, h - .012f, .45f), Vec3(-.45f, h - .012f, .45f), c.skin == K::Metal ? kCool * .8f : kWarm * .8f);
    for (float x : { -.47f, .47f }) beam(metal, Vec3(x, h - .012f, -.47f), Vec3(x, h - .012f, .47f), .015f, c.trim);
    for (float z : { -.47f, .47f }) beam(metal, Vec3(-.47f, h - .012f, z), Vec3(.47f, h - .012f, z), .015f, c.trim);
}

void towerSlide(TowerKind kind, int side, NyPart& out) {
    using namespace towercore;
    const CabLook c = cabLook(kind);
    const float w = .5f * kDoorWide + .01f, h = kDoorHigh + .02f, t = .018f;
    Mesh& m = out.of(K::Metal);
    const Vec3 col = c.trim * .75f;
    for (int s = 0; s < 2; ++s) {
        const Vec3 n(0, 0, s ? 1.0f : -1.0f);
        const Vec3 r = cross(n, Vec3(0, 1, 0));
        const Face f = looking(Vec3(r.x * (float)side > 0 ? 0 : (float)side * w, 0, 0) + n * t, n, w);
        panel(m, f, 0, w, .004f, h, 0, col);
        if (c.panels) {                                         // pressed brass: a tall field with a fan at its head
            bar(m, f, .07f, w - .07f, .15f, .16f, 0, .006f, c.trim * 1.3f);
            for (float q : { .07f, w - .08f }) bar(m, f, q, q + .01f, .15f, 1.95f, 0, .006f, c.trim * 1.3f);
            bar(m, f, .07f, w - .07f, 1.94f, 1.95f, 0, .006f, c.trim * 1.3f);
            const float x0 = r.x * (float)side > 0 ? .08f : w - .08f, dir = r.x * (float)side > 0 ? 1.0f : -1.0f;
            for (int i = 0; i < 5; ++i) {
                const float a = PI * .5f * ((float)i + .3f) / 5.0f;
                beam(m, f.at(x0, 1.45f, .002f), f.at(x0 + dir * .36f * std::cos(a), 1.45f + .44f * std::sin(a), .002f), .005f, c.trim * 1.4f);
            }
        }
        bar(m, f, r.x * (float)side > 0 ? 0.0f : w - .012f, r.x * (float)side > 0 ? .012f : w, .004f, h, 0, .003f, kRubber);
    }
    facing(m, Vec3((float)-side, 0, 0), Vec3(0, .004f, -t), Vec3(0, .004f, t), Vec3(0, h, t), Vec3(0, h, -t), kRubber * 2.0f);
}

void towerFlame(NyPart& out) {
    // One thin tongue, bent twice, yellow at the foot and dark red where it goes out. Its colours are kept low:
    // a light this near washes anything brighter to white, and then it is a paper cone.
    const size_t from = out.glow.verts.size();
    std::vector<Ring> ring;
    for (int i = 0; i <= 12; ++i) {
        const float y = (float)i / 12;
        ring.push_back({ std::max(.0002f, .085f * std::pow(1 - y, .8f) * (.45f + 1.9f * y * (1.25f - y))), y });
    }
    lathe(out.glow, Vec3(0, 0, 0), ring, Vec3(1, 1, 1), 10);
    static const Vec3 c[] = { Vec3(.50f, .22f, .035f), Vec3(.55f, .15f, .012f), Vec3(.34f, .045f, .004f), Vec3(.07f, .006f, .001f) };
    for (size_t v = from; v < out.glow.verts.size(); ++v) {
        SimpleVertex& q = out.glow.verts[v];
        const float y = clampf(q.pos.y, 0, 1), at = 3 * y;
        const int k = std::min(2, (int)at);
        q.col = c[k] + (c[k + 1] - c[k]) * (at - (float)k);
        q.pos.x = q.pos.x * (1 - .35f * y) + .10f * y * std::sin(5.2f * y);
        q.pos.z = q.pos.z * .7f + .07f * y * std::sin(3.6f * y + 1.0f);
    }
}
void towerCradleModel(NyPart& out) {
    Mesh &m = out.of(K::Metal), &wood = out.of(K::Wood);
    const Face f{ Vec3(1.2f, 0, .35f), Vec3(-1, 0, 0), Vec3(0, 0, 1), 2.4f };
    crate(wood, f, 0, 2.4f, -.06f, 0, -.70f, 0, kOak * .8f, 0);
    for (float y : { .45f, .95f }) {
        const float z0 = -.35f, z1 = .35f;
        for (float z : { z0, z1 }) rod(m, Vec3(-1.2f, y, z), Vec3(1.2f, y, z), .018f, .018f, kSteel, 6);
        for (float x : { -1.2f, 1.2f }) rod(m, Vec3(x, y, z0), Vec3(x, y, z1), .018f, .018f, kSteel, 6);
    }
    for (float x : { -1.2f, 0.0f, 1.2f }) for (float z : { -.35f, .35f }) rod(m, Vec3(x, 0, z), Vec3(x, .95f, z), .016f, .016f, kSteel, 6);
    // The stirrups and the ropes, as far as one sees them.
    for (float x : { -1.05f, 1.05f }) {
        for (float z : { -.35f, .35f }) rod(m, Vec3(x, .95f, z), Vec3(x, 2.1f, 0), .014f, .014f, kSteel, 5);
        rod(m, Vec3(x, 2.1f, 0), Vec3(x, 26.0f, 0), .009f, .009f, kIron, 4);
    }
    lathe(m, Vec3(.7f, 0, .1f), { { .12f, 0 }, { .15f, .26f }, { .13f, .26f }, { .11f, .05f } }, kSteel * .8f, 12);        // a bucket
    rod(wood, Vec3(-.8f, .02f, .30f), Vec3(-.62f, 1.25f, .32f), .012f, .012f, kOak, 5);
}

} // namespace pm
