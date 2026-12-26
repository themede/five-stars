#include "NyShops.h"
#include "NyShopsKit.h"
#include <algorithm>
#include <cstdio>

namespace pm {
using namespace nyshop;
namespace {

// Behind the window, further in, the back room. From across the avenue the second is 29 m
// away at the most; further along the pavement one looks at the glass too flatly to miss it.
constexpr float kFrontRange = 150.0f, kRoomRange[3] = { 45.0f, 29.0f, 20.0f };

// Every trade about as often as the next, none twice within sight of itself, the
// ones that need a wide house first in line for one.
std::vector<ShopKind> handOut(const std::vector<NyShopLot>& lots) {
    std::vector<ShopKind> got;
    int count[(int)ShopKind::Count] = {};
    Dice g(0x5A0F5u);
    for (size_t i = 0; i < lots.size(); ++i) {
        const NyRect& r = lots[i].at;
        const float wide = r.z1 - r.z0, x = .5f * (r.x0 + r.x1), z = .5f * (r.z0 + r.z1);
        int best = 0;
        float least = 1e9f;
        for (int k = 0; k < (int)ShopKind::Count; ++k) {
            const float need = leastWidth((ShopKind)k);
            if (wide - .5f < need) continue;
            float score = 10.0f * (float)count[k] + 6.0f * g.f() - 9.0f * std::max(0.0f, need - 7.0f) / 3.0f;
            if (count[k] >= 4) score += 1000.0f;             // there are four names to a trade
            for (size_t j = 0; j < i; ++j) {
                if ((int)got[j] != k) continue;
                const NyRect& o = lots[j].at;
                const float away = std::hypot(.5f * (o.x0 + o.x1) - x, .5f * (o.z0 + o.z1) - z);
                if (away < 320.0f) score += 40.0f * (1.0f - away / 320.0f);
            }
            if (score < least) { least = score; best = k; }
        }
        got.push_back((ShopKind)best);
        ++count[best];
    }
    return got;
}

// Is the pavement before a door at x free of what others have put there?
bool approach(const Shop& s, const std::vector<NewYork::Solid>& about, float x) {
    const Vec3 a = s.f.at(x - .95f, 0, -2.4f), b = s.f.at(x + .95f, 0, .3f);
    const float x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), z0 = std::min(a.z, b.z), z1 = std::max(a.z, b.z);
    for (const NewYork::Solid& o : about)
        if (o.center.y - o.half.y < 2.2f && o.center.y + o.half.y > .1f && o.center.x + o.half.x > x0 && o.center.x - o.half.x < x1 &&
            o.center.z + o.half.z > z0 && o.center.z - o.half.z < z1) return false;
    return true;
}

// What stands on the shop, so its piers are the same brick.
void houseOver(const NewYork& city, Shop& s) {
    const Vec3 c = s.f.at(0, s.lot.high + 1.0f, .5f * s.D);
    for (const NyBlock& b : city.blocks()) {
        if (b.away(c) > 0.0f) continue;
        for (const NyBox& k : b.boxes)
            if (std::fabs(k.center.x - c.x) < k.half.x && std::fabs(k.center.z - c.z) < k.half.z && std::fabs(k.center.y - c.y) < k.half.y) { s.house = k.tint; s.houseSkin = k.skin; return; }
    }
    s.house = Vec3(.40f, .27f, .22f);
}

void lights(Shop& s, Pen p) {
    const Look& l = s.look;
    const int n = 2, rows = s.half > 5.5f ? 2 : 1;
    for (int i = 0; i < n; ++i) p.lamp(0, s.ceil - .35f, lerpf(s.z0, s.z1, ((float)i + .5f) / (float)n), l.light, std::min(190.0f, l.power * (s.half > 6 ? 1.6f : 1.25f)), s.half > 6 ? 16.0f : 14.0f);
    const Vec3 shade = l.dado * .8f + Vec3(.02f, .02f, .02f);
    const int look = s.g.n(3);
    for (int r = 0; r < rows; ++r) {
        const float x = rows == 1 ? 0.0f : (r ? .45f : -.45f) * s.half;
        const int hang = std::max(2, (int)(s.len() / (l.lights == Lights::Tubes ? 3.4f : 2.7f)));
        for (int i = 0; i < hang; ++i) {
            const float z = lerpf(s.z0, s.z1, ((float)i + .5f) / (float)hang);
            switch (l.lights) {
            case Lights::Tubes:    tube(p, x - .16f, x + .16f, z - .75f, z + .75f, s.ceil, l.light); break;
            case Lights::Pendants: for (float k : { -.34f, .34f }) pendant(p, x + k * s.half * (rows == 1 ? 1.0f : .6f), s.ceil, z, .55f, shade, l.light, look); break;
            case Lights::Globes:   for (float k : { -.38f, .38f }) pendant(p, x + k * s.half * (rows == 1 ? 1.0f : .6f), s.ceil, z, .22f, ink::brass, l.light, 1); break;
            case Lights::Spots:
                p.slab(S::Metal, x - .9f, x + .9f, s.ceil - .10f, s.ceil - .06f, z - .02f, z + .02f, ink::black, Whole);
                for (float k : { -.7f, 0.0f, .7f }) {
                    p.pipe(p.of(S::Metal), Vec3(x + k, s.ceil - .12f, z), Vec3(x + k * 1.25f, s.ceil - .30f, z), .03f, .055f, ink::black, 7);
                    p.disc(p.glow(), Vec3(x + k * 1.25f, s.ceil - .30f, z), Vec3(k * .3f, -1, 0), .05f, l.light, 7);
                }
                break;
            }
        }
    }
}

// Floor, panelling, skirting and ceiling of the sales room, over the bare box.
void dress(Shop& s) {
    const Look& l = s.look;
    Pen p = s.pen();
    const float h = s.half, z0 = s.zf + kThickFront, z1 = s.z1;
    Dice g(s.g.s ^ 0xF100Bu);
    const float y = .032f;
    if (l.floor == FloorKind::Checks || l.floor == FloorKind::Tiles) {
        const float want = l.floor == FloorKind::Checks ? .55f : .80f;
        const int nx = std::max(2, (int)std::lround(2 * h / want)), nz = std::max(2, (int)std::lround((z1 - z0) / want));
        const float dx = 2 * h / (float)nx, dz = (z1 - z0) / (float)nz;
        for (int i = 0; i < nx; ++i)
            for (int k = 0; k < nz; ++k) {
                const float x = -h + dx * (float)i, z = z0 + dz * (float)k;
                if (l.floor == FloorKind::Checks) { if ((i + k) % 2) p.floor(S::Stone, x, x + dx, z, z + dz, y, l.floorB); }
                else p.floor(S::Stone, x + .012f, x + dx - .012f, z + .012f, z + dz - .012f, y, l.floorA * g.in(.95f, 1.35f));
            }
    } else if (l.floor == FloorKind::Boards) {
        const int n = std::max(6, (int)(2 * h / .24f));
        for (int i = 0; i < n; ++i) {
            float z = z0;
            const float x = -h + 2 * h * (float)i / (float)n;
            while (z < z1 - .01f) {
                float e = std::min(z1, z + g.in(2.6f, 5.0f));
                if (z1 - e < .6f) e = z1;
                p.floor(S::Wood, x + .004f, x + 2 * h / (float)n - .004f, z, e - .006f, y, lerp(l.floorA, l.floorB, .5f * g.f()) * g.in(.9f, 1.15f));
                z = e;
            }
        }
    } else {
        // Lino has a border; concrete has joints.
        const Vec3 line = l.floor == FloorKind::Lino ? l.floorB : l.floorA * .55f;
        if (l.floor == FloorKind::Lino) {
            for (float k : { -1.0f, 1.0f }) p.floor(S::Stone, k > 0 ? h - .45f : -h + .25f, k > 0 ? h - .25f : -h + .45f, z0, z1, y, line);
        } else {
            for (float z = z0 + 2.5f; z < z1; z += 2.5f) p.floor(S::Stone, -h, h, z, z + .03f, y, line);
            for (float x = -h + 2.5f; x < h; x += 2.5f) p.floor(S::Stone, x, x + .03f, z0, z1, y, line);
        }
    }
    // A mat inside the door, its edge brass.
    p.slab(S::Metal, s.door - .72f, s.door + .72f, .02f, .042f, z0 + .10f, z0 + 1.15f, ink::brass * .7f, Standing);
    p.floor(S::Plaster, s.door - .68f, s.door + .68f, z0 + .14f, z0 + 1.11f, .048f, ink::black * 1.6f);

    const float d0 = s.backDoor - .65f, d1 = s.backDoor + .65f;
    auto along = [&](float y0, float y1, float t, const Vec3& col, bool lid) {
        for (float k : { -1.0f, 1.0f }) p.slab(S::Wood, k > 0 ? h - t : -h, k > 0 ? h : -h + t, y0, y1, z0, z1, col, Left | Right | (lid ? Top : Front));
        p.slab(S::Wood, -h, d0 - .10f, y0, y1, z1 - t, z1, col, Back | (lid ? Top : Back));
        p.slab(S::Wood, d1 + .10f, h, y0, y1, z1 - t, z1, col, Back | (lid ? Top : Back));
    };
    if (l.dadoHigh > 0) {
        along(.02f, l.dadoHigh, .02f, l.dado, false);
        along(l.dadoHigh, l.dadoHigh + .06f, .045f, l.dado * .7f, true);
    } else along(.02f, .14f, .03f, l.dado * .5f + Vec3(.05f, .05f, .05f), true);
    // The way to the back: a casing, and a curtain of beads or a plain board over it.
    for (float x : { d0 - .10f, d1 }) p.slab(S::Wood, x, x + .10f, 0, 2.40f, z1 - .05f, z1, l.frame * 1.2f, Back | Left | Right);
    p.slab(S::Wood, d0 - .10f, d1 + .10f, 2.30f, 2.42f, z1 - .05f, z1, l.frame * 1.2f, Whole);
    p.face(p.of(S::Plaster), s.backDoor - .34f, s.backDoor + .34f, 2.52f, 2.68f, z1 - .02f, ink::white, -1);
    p.text(p.of(S::Plaster), s.kind == ShopKind::Bar || s.kind == ShopKind::Diner ? "REST ROOM" : "STAFF", s.backDoor, 2.60f, z1 - .028f, .075f, ink::red, { .2f }, -1);
    if (l.tin) {                                              // pressed tin: a grid of ribs and a rose in the squares
        const int nx = std::max(3, (int)(2 * h / 1.0f)), nz = std::max(4, (int)((z1 - z0) / 1.0f));
        const Vec3 rib = l.ceiling * .78f;
        for (int i = 0; i <= nx; ++i) { const float x = -h + 2 * h * (float)i / (float)nx; p.slab(S::Metal, x - .025f, x + .025f, s.ceil - .03f, s.ceil, z0, z1, rib, Left | Right | Under); }
        for (int k = 0; k <= nz; ++k) { const float z = lerpf(z0, z1, (float)k / (float)nz); p.slab(S::Metal, -h, h, s.ceil - .032f, s.ceil, z - .025f, z + .025f, rib, Front | Back | Under); }
    } else {
        // Pipes and a sprinkler line, painted over with the ceiling.
        const float x = -s.a * h * .82f;
        p.pipe(S::Metal, Vec3(x, s.ceil - .09f, z0), Vec3(x, s.ceil - .09f, z1), .035f, l.ceiling * .8f, 5);
        for (float z = z0 + 1.5f; z < z1; z += 3.0f) p.pipe(S::Metal, Vec3(x, s.ceil - .09f, z), Vec3(x, s.ceil - .22f, z), .012f, ink::brass, 4);
    }
    lights(s, p);
}

using Fill = void (*)(Shop&);
const Fill kFill[(int)ShopKind::Count] = { deli, diner, pizza, coffee, bakery, bar, barber, laundry, gym, betting,
                                           books, records, clothes, shoes, flowers, hardware, pawn, pharmacy, electronics, surplus };

void build(const NewYork& city, Shop& s) {
    const NyRect& r = s.lot.at;
    const Vec3 in = s.lot.out * -1.0f;
    const bool ew = s.lot.out.x != 0.0f;
    s.W = ew ? r.z1 - r.z0 : r.x1 - r.x0;
    s.D = ew ? r.x1 - r.x0 : r.z1 - r.z0;
    s.f = Frame::facing(Vec3(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1)) - in * (.5f * s.D), in);
    s.half = .5f * s.W - kWall;
    lookOf(s);
    s.zf = s.look.recess;
    s.z0 = s.zf + kThickFront;
    s.z2 = s.D - kWall;
    s.z1 = std::min(s.z1, s.z2 - 3.0f);
    houseOver(city, s);

    // The door: at one end of a narrow front, wherever nobody has left a fruit stand.
    const float side = .5f * s.W - .34f - kDoorHalf - .75f;
    const float first = s.g.chance(.5f) ? side : -side;
    const float tries[3] = { s.W > 12.5f ? first * .35f : first, s.W > 12.5f ? -first * .35f : -first, 0.0f };
    std::vector<NewYork::Solid> about;
    city.solidsNear(s.f.o, .5f * s.W + 4.0f, about);
    for (const NewYork::Solid& o : s.out->solids) if (lengthXZ(o.center - s.f.o) < s.W + 4.0f + o.half.x + o.half.z) about.push_back(o);
    s.door = tries[0];
    for (float x : tries) if (approach(s, about, x)) { s.door = x; break; }
    s.a = s.door > .01f ? -1.0f : s.door < -.01f ? 1.0f : s.g.chance(.5f) ? 1.0f : -1.0f;
    s.g.grain = clampf(2.0f * s.half * (s.z1 - s.z0) / 95.0f, 1.0f, 2.0f);
    s.backDoor = -s.a * (s.half - 1.15f);

    buildShell(s);
    s.out->doors.push_back(s.f.at(s.door, 0, 0));
    buildFront(s);
    dress(s);
    kFill[(int)s.kind](s);
    // The windows, left and right of the door.
    const float e = .5f * s.W - .40f, d = kDoorHalf + .10f, deep = .72f;
    for (int i = 0; i < 2; ++i) {
        const float x0 = i ? s.door + d : -e, x1 = i ? e : s.door - d;
        if (x1 - x0 < .7f) continue;
        Pen w = s.pen().in(.5f * (x0 + x1), s.look.sill, s.z0 + deep, 2);
        w.slab(S::Wood, -.5f * (x1 - x0), .5f * (x1 - x0), -s.look.sill, .02f, 0, deep, s.look.frame * 1.2f + Vec3(.02f, .02f, .02f), Back | Top | Left | Right);
        w.solid(-.5f * (x1 - x0), .5f * (x1 - x0), -s.look.sill, .02f, 0, deep, Surface::Wood);
        window(s, w.in(0, .02f, 0), x1 - x0, deep);
    }
    buildBackRoom(s);

    auto room = [&](float za, float zb, float ambient, float muffle, const char* what) {
        const Vec3 a = s.f.at(-s.half, 0, za), b = s.f.at(s.half, s.ceil, zb);
        NyRoom n;
        n.lo = minV(a, b); n.hi = maxV(a, b);
        n.ambient = ambient; n.muffle = muffle;
        std::snprintf(n.name, sizeof n.name, "%s", what);
        s.out->rooms.push_back(n);
    };
    room(s.z0, s.z1, s.look.ambient, .55f, s.name);
    room(s.z1, s.z2, .14f, .80f, "Back room");
}
}

namespace {
// Paints are mixed by multiplying; what came out too bright or too black is brought back here.
void tame(NyPart& p) {
    for (SimpleMeshData& m : p.skin)
        for (SimpleVertex& v : m.verts) {
            const float top = std::max({ v.col.x, v.col.y, v.col.z });
            if (top > .84f) v.col = v.col * (.84f / top);
            else if (top < .012f) v.col = v.col + Vec3(.010f, .010f, .010f);
        }
    for (SimpleVertex& v : p.glow.verts) { const float top = std::max({ v.col.x, v.col.y, v.col.z }); if (top > 1.0f) v.col = v.col * (1.0f / top); }
}
}

namespace {
// A room in three slices from the street inwards: from the far pavement only the first is near.
void slice(const Shop& s, std::vector<NyPart>& parts) {
    NyPart cut[3];
    const float at[2] = { s.z0 + .45f * (s.z1 - s.z0), s.z1 + .10f };
    std::vector<int> moved;
    auto share = [&](const SimpleMeshData& from, SimpleMeshData* const to[3]) {
        moved.assign(3 * from.verts.size(), -1);
        for (size_t i = 0; i + 2 < from.idx.size(); i += 3) {
            const Vec3 c = (from.verts[from.idx[i]].pos + from.verts[from.idx[i + 1]].pos + from.verts[from.idx[i + 2]].pos) * (1.0f / 3.0f);
            const float z = dot(c - s.f.o, s.f.z);
            const int k = z < at[0] ? 0 : z < at[1] ? 1 : 2;
            for (size_t j = 0; j < 3; ++j) {
                int& v = moved[3 * from.idx[i + j] + (size_t)k];
                if (v < 0) { v = (int)to[k]->verts.size(); to[k]->verts.push_back(from.verts[from.idx[i + j]]); }
                to[k]->idx.push_back((uint32_t)v);
            }
        }
    };
    for (int q = 0; q < (int)S::Count; ++q) { SimpleMeshData* const to[3] = { &cut[0].skin[q], &cut[1].skin[q], &cut[2].skin[q] }; share(s.room.skin[q], to); }
    SimpleMeshData* const to[3] = { &cut[0].glow, &cut[1].glow, &cut[2].glow };
    share(s.room.glow, to);
    for (int k = 0; k < 3; ++k) { NyPart& p = cut[k]; p.range = kRoomRange[k]; if (!p.empty()) parts.push_back(std::move(p)); }
}
}

void buildNyShops(const NewYork& city, const RoadNet&, NyDetail& out) {
    const std::vector<NyShopLot>& lots = city.shopLots();
    const std::vector<ShopKind> kinds = handOut(lots);
    int nth[(int)ShopKind::Count] = {};
    NyPatches shells(200.0f, 0.0f);                          // a few big ones: never dropped, seldom many
    std::vector<NyPart> parts;
    for (size_t i = 0; i < lots.size(); ++i) {
        Shop s;
        s.lot = lots[i];
        s.kind = kinds[i];
        s.index = (int)i;
        s.nth = nth[(int)s.kind]++;
        s.g = Dice(0x53484F50u ^ (uint32_t)(i * 7919u + 13u));
        s.out = &out;
        build(city, s);
        for (NyPart* p : { &s.shell, &s.front, &s.room }) tame(*p);
        NyPart& far_ = shells.at(s.f.at(0, 0, .5f * s.D));
        for (int k = 0; k < (int)S::Count; ++k) {
            SimpleMeshData& to = far_.skin[k];
            const SimpleMeshData& from = s.shell.skin[k];
            const uint32_t base = (uint32_t)to.verts.size();
            to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
            for (uint32_t v : from.idx) to.idx.push_back(base + v);
        }
        s.front.range = kFrontRange;
        parts.push_back(std::move(s.front));
        slice(s, parts);
    }
    shells.into(out);
    for (NyPart& p : parts) out.parts.push_back(std::move(p));
}

} // namespace pm
