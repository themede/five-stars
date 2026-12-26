#include "NewYorkRender.h"
#include "NyRelief.h"
#include "LandHeight.h"
#include "NyGrime.h"
#include "NyKinds.h"
#include "NyEdges.h"
#include "NyWalks.h"
#include "Roads.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

namespace pm {


using namespace nymesh;

// ================================= views =====================================
Frustum::Frustum(const Mat4& m) {
    // Row vectors: clip = p * M, so the planes come out of the columns.
    auto col = [&](int c, int r) { return m.m[r][c]; };
    for (int r = 0; r < 4; ++r) {
        p[0][r] = col(3, r) + col(0, r);
        p[1][r] = col(3, r) - col(0, r);
        p[2][r] = col(3, r) + col(1, r);
        p[3][r] = col(3, r) - col(1, r);
        p[4][r] = col(2, r);
        p[5][r] = col(3, r) - col(2, r);
    }
}
bool Frustum::sees(const Vec3& lo, const Vec3& hi) const {
    for (const float* q : p) {
        const float d = q[0] * (q[0] > 0 ? hi.x : lo.x) + q[1] * (q[1] > 0 ? hi.y : lo.y) +
                        q[2] * (q[2] > 0 ? hi.z : lo.z) + q[3];
        if (d < 0) return false;
    }
    return true;
}

Material nyMaterial(NySkin s) {
    Material m;
    switch (s) {
    case NySkin::Metal: m = Materials::gunmetal(); m.metallic = 0.35f; m.roughness = 0.55f; return m;
    case NySkin::Ironwork: case NySkin::ZincSheet: case NySkin::TreadPlate: m.metallic = 0.20f; m.roughness = 0.60f; return m;
    case NySkin::Spangled: m.metallic = 0.45f; m.roughness = 0.50f; return m;
    case NySkin::Bronze: m.metallic = 0.85f; m.roughness = 0.38f; return m;
    case NySkin::Patina: m.roughness = 0.75f; return m;
    case NySkin::Wood: case NySkin::Clapboard: case NySkin::Shingles: case NySkin::Vinyl: case NySkin::Planks: case NySkin::Staves: return Materials::wood();
    case NySkin::Pavement: case NySkin::Asphalt: case NySkin::Hexes: case NySkin::WalkOld: case NySkin::WalkDark: case NySkin::Bluestone: return Materials::concrete();
    case NySkin::Grass: case NySkin::Sand: case NySkin::Soil: return Materials::dirt();
    // Polished, glazed or woven: the grain of concrete has no business on these.
    case NySkin::Terrazzo: case NySkin::Lino: case NySkin::WallTile: m.roughness = 0.40f; return m;
    case NySkin::RedGranite: case NySkin::Marble: case NySkin::BrickWhite: m.roughness = 0.45f; return m;
    case NySkin::SheetLino: case NySkin::HexMosaic: case NySkin::PressedTin: case NySkin::SignBoard: m.roughness = 0.45f; return m;
    case NySkin::Herringbone: case NySkin::Varnished: m.roughness = 0.36f; return m;
    case NySkin::Softwood: return Materials::wood();
    case NySkin::Brushed: m.metallic = 0.70f; m.roughness = 0.42f; return m;
    case NySkin::QuiltSteel: m.metallic = 0.75f; m.roughness = 0.30f; return m;
    case NySkin::Corrugated: m.metallic = 0.25f; m.roughness = 0.55f; return m;
    case NySkin::RivetPlate: m.metallic = 0.10f; m.roughness = 0.52f; return m;
    case NySkin::BlackBag: m.roughness = 0.34f; return m;
    case NySkin::Woods: case NySkin::Gravel: case NySkin::Pavers: m.roughness = 0.92f; return m;
    case NySkin::Chrome: m.metallic = 0.90f; m.roughness = 0.16f; return m;
    case NySkin::GoldLeaf: m.metallic = 0.90f; m.roughness = 0.32f; return m;
    case NySkin::Hide: m.roughness = 0.52f; return m;
    case NySkin::Moulded: m.roughness = 0.44f; return m;
    case NySkin::SteelPaint: case NySkin::RollGate: m.roughness = 0.43f; return m;
    case NySkin::WallPaint: case NySkin::StripePaper: case NySkin::Damask: m.roughness = 0.74f; return m;
    case NySkin::Rust: case NySkin::Velvet: case NySkin::PierTimber: case NySkin::RoadSlab: m.roughness = 0.90f; return m;
    case NySkin::SlateRoof: m.roughness = 0.62f; return m;
    case NySkin::Screed: m.roughness = 0.42f; return m;
    case NySkin::BlackMarble: case NySkin::GreenMarble: case NySkin::SienaMarble: case NySkin::RoseMarble: m.roughness = 0.20f; return m;
    case NySkin::FloorStrip: case NySkin::Tarpaulin: m.roughness = 0.40f; return m;
    case NySkin::RugField: case NySkin::Baize: case NySkin::SlateBoard: case NySkin::Burlap: case NySkin::PlySheet: m.roughness = 0.88f; return m;
    case NySkin::QuarryTile: case NySkin::Wainscot: case NySkin::BrushPaint: m.roughness = 0.52f; return m;
    case NySkin::DressedStone: m.roughness = 0.80f; return m;
    case NySkin::FigureCarpet: m.roughness = 0.94f; return m;
    case NySkin::BrightCopper: m.metallic = 0.92f; m.roughness = 0.28f; return m;
    case NySkin::BlackRubber: case NySkin::Wicker: m.roughness = 0.78f; return m;
    case NySkin::WetSand: m.roughness = 0.46f; return m;
    case NySkin::Paper: case NySkin::Linen: case NySkin::RoofShingle: case NySkin::BrickPave: m.roughness = 0.90f; return m;
    case NySkin::Enamel: m.roughness = 0.24f; return m;
    case NySkin::SilverRoof: m.roughness = 0.55f; return m;
    case NySkin::Hoarding: m.roughness = 0.65f; return m;
    case NySkin::Carpet: case NySkin::AwningCloth: case NySkin::DropCeiling: case NySkin::Ballast: m.roughness = 0.93f; return m;
    default: return Materials::stone();
    }
}

void NewYorkRender::Chunk::bound() {
    auto grow = [&](const SimpleMeshData& m) {
        for (const SimpleVertex& v : m.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
    };
    for (const SimpleMeshData& m : skin) grow(m);
    grow(glass);
    grow(paint);
    grow(glow);
    grow(dirt);
}

// ================================= baking ====================================
// The walls of one chunk that dirt runs down and splashes up.
static void layGrime(NewYorkRender::Chunk& c, const std::function<bool(const Vec3&)>& hidden) {
    NyGrime g(c.dirt);
    for (NySkin s : { NySkin::Brick, NySkin::Stone, NySkin::Plaster, NySkin::Brownstone, NySkin::FaceBrick, NySkin::BrickBurnt, NySkin::BrickOrange,
                      NySkin::BrickWhite, NySkin::BrickIron, NySkin::BrickRoman, NySkin::Granite, NySkin::Travertine, NySkin::Terracotta,
                      NySkin::BoardConcrete, NySkin::Pebbled }) g.walls(c.skin[(int)s], hidden);
}
// Paving in the open is greyer than the same stone in a hall.
static void weather(NewYorkRender::Chunk& c) {
    for (NySkin s : { NySkin::Pavement, NySkin::Hexes, NySkin::WalkOld, NySkin::WalkDark, NySkin::Bluestone, NySkin::Stone, NySkin::Roofing })
        for (auto& v : c.skin[(int)s].verts) if (v.nrm.y > .5f) v.col = v.col * .74f;
}

static float levelOf(const CityFacade& f) {
    const NyRelief::Lot* l = NyRelief::lotAt(f.center.x, f.center.z);
    return l ? l->y : 0.0f;
}

// Dirt, onto the hill. What hangs on a house or lies on its roof goes up with it. What lies on
// the ground bends with the ground: in short pieces, and a hair higher, for the sheets below
// are cut at other places.
static void liftDirt(SimpleMeshData& m) {
    if (!NyRelief::on() || m.verts.empty()) return;
    SimpleMeshData out;
    out.verts.reserve(m.verts.size()); out.idx.reserve(m.idx.size());
    for (size_t q = 0; q + 3 < m.verts.size(); q += 4) {                 // NyGrime lays four corners to a piece
        const SimpleVertex* v = &m.verts[q];
        const Vec3 mid = (v[0].pos + v[2].pos) * .5f;
        const bool lies = v[0].nrm.y > .5f;
        const NyRelief::Lot* lot = NyRelief::lotAt(mid.x - v[0].nrm.x * .1f, mid.z - v[0].nrm.z * .1f);
        const bool hill = NyRelief::raised(mid);
        const bool bends = hill && lies && !lot && mid.y < .3f;
        const float by = lot ? lot->y : hill && !bends ? NyRelief::datum(mid - v[0].nrm * .1f) : 0.0f;
        const int nu = bends ? std::max(1, (int)std::ceil(lengthXZ(v[1].pos - v[0].pos) / 1.2f)) : 1;
        const int nv = bends ? std::max(1, (int)std::ceil(lengthXZ(v[3].pos - v[0].pos) / 1.2f)) : 1;
        const uint32_t at = (uint32_t)out.verts.size();
        for (int j = 0; j <= nv; ++j)
            for (int i = 0; i <= nu; ++i) {
                const float s = (float)i / (float)nu, t = (float)j / (float)nv;
                auto mix = [&](float a, float b, float c, float d) { return lerpf(lerpf(a, b, s), lerpf(d, c, s), t); };
                SimpleVertex w = v[0];
                w.pos = lerp(lerp(v[0].pos, v[1].pos, s), lerp(v[3].pos, v[2].pos, s), t);
                w.pos.y += bends ? NyRelief::street(w.pos.x, w.pos.z) + .006f : by;
                for (int k = 0; k < 2; ++k) w.uv[k] = mix(v[0].uv[k], v[1].uv[k], v[2].uv[k], v[3].uv[k]);
                w.tan[0] = (int8_t)std::lround(mix(v[0].tan[0], v[1].tan[0], v[2].tan[0], v[3].tan[0]));
                out.verts.push_back(w);
            }
        const uint32_t row = (uint32_t)nu + 1;
        for (uint32_t j = 0; j < (uint32_t)nv; ++j)
            for (uint32_t i = 0; i < (uint32_t)nu; ++i) {
                const uint32_t a = at + j * row + i;
                out.idx.insert(out.idx.end(), { a, a + 1, a + row + 1, a, a + row + 1, a + row });
            }
    }
    m = std::move(out);
}

// A block is made on the flat plan, dirt and all. This puts it on the hill piece by piece.
struct Raising {
    enum How { Ground, Loose, House };                       // bends with the street, by what it is near, by one height
    struct Piece { size_t skin, vert, idx; How how; float by; };
    const NewYorkRender::Chunk& c;
    const bool on;
    std::vector<Piece> pieces;
    // All that is added to a sheet from here on, until the next call for that sheet.
    void from(NySkin s, How how, float by = 0.0f) {
        if (on) pieces.push_back({ (size_t)s, c.skin[(size_t)s].verts.size(), c.skin[(size_t)s].idx.size(), how, by });
    }
    void lift(NewYorkRender::Chunk& out) const {
        if (!on) return;
        for (size_t s = 0; s < (size_t)NySkin::Count; ++s) {
            SimpleMeshData& m = out.skin[s];
            if (m.idx.empty()) continue;
            SimpleMeshData part[2], all;                     // Ground, Loose
            std::vector<Piece> own;
            for (const Piece& p : pieces) if (p.skin == s) own.push_back(p);
            auto take = [&](SimpleMeshData& to, size_t v0, size_t v1, size_t i0, size_t i1, float by) {
                const uint32_t base = (uint32_t)to.verts.size();
                for (size_t v = v0; v < v1; ++v) { to.verts.push_back(m.verts[v]); to.verts.back().pos.y += by; }
                for (size_t i = i0; i < i1; ++i) to.idx.push_back(m.idx[i] - (uint32_t)v0 + base);
            };
            std::vector<size_t> now(own.size(), 0);          // where the triangles of a House piece went
            for (size_t k = 0; k < own.size(); ++k) {
                if (own[k].how == House) now[k] = all.idx.size();
                const size_t v1 = k + 1 < own.size() ? own[k + 1].vert : m.verts.size(), i1 = k + 1 < own.size() ? own[k + 1].idx : m.idx.size();
                take(own[k].how == House ? all : part[own[k].how], own[k].vert, v1, own[k].idx, i1, own[k].how == House ? own[k].by : 0.0f);
            }
            // Things that can be knocked down know their triangles by number. They are all in House pieces.
            for (NyPart::Own& o : out.owned) if (o.sheet == (int)s)
                for (size_t k = own.size(); k-- > 0;) if (own[k].idx <= o.first) { o.first = (uint32_t)(now[k] + (o.first - own[k].idx)); break; }
            NyRelief::lift(part[Ground], true);
            NyRelief::lift(part[Loose]);
            for (const SimpleMeshData& p : part) {
                const uint32_t base = (uint32_t)all.verts.size();
                all.verts.insert(all.verts.end(), p.verts.begin(), p.verts.end());
                for (uint32_t i : p.idx) all.idx.push_back(i + base);
            }
            m = std::move(all);
        }
    }
};

void NewYorkRender::bakeFar(const NyBlock& b, const std::vector<NyRect>& cuts, const RoadNet& net, int id, Chunk& out) {
    const NyEdges edges(b, net);
    std::vector<NyRect> holes;
    std::vector<const NyRelief::Lot*> lots;                  // on a hill: its houses
    for (const NyRelief::Lot& l : NyRelief::lots())
        if (l.at.x0 >= b.px0 && l.at.x1 <= b.px1 && l.at.z0 >= b.pz0 && l.at.z1 <= b.pz1) lots.push_back(&l);
    Raising hill{ out, !lots.empty(), {} };
    if (b.zone != NyZone::Shore) {
        const Vec3 c(0.5f * (b.px0 + b.px1), 0.012f, 0.5f * (b.pz0 + b.pz1));
        for (const NyRect& r : cuts)
            if (r.x1 > b.px0 && r.x0 < b.px1 && r.z1 > b.pz0 && r.z0 < b.pz1) holes.push_back(r);
        for (const NyBox& x : b.boxes)
            if ((x.skin == NySkin::Grass || x.skin == NySkin::Asphalt) && x.half.y < 0.05f && x.half.x > 20.0f && x.half.z > 5.0f) {
                holes.push_back({ x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z });
            }
        hill.from(NySkin::KerbStone, Raising::Ground);
        hill.from(NySkin::Pavement, Raising::Ground);
        edges.lay(holes, out);
        std::vector<NyRect> houses;
        for (const NyRelief::Lot* l : lots) houses.push_back(l->at);
        // In stretches, each owner's own: see NyWalks.h.
        const std::vector<float> cx = nyStretches(b.px0, b.px1, 51u + (uint32_t)id), cz = nyStretches(b.pz0, b.pz1, 52u + (uint32_t)id);
        for (size_t i = 0; i + 1 < cx.size(); ++i)
            for (size_t k = 0; k + 1 < cz.size(); ++k) {
                const float x0 = cx[i], x1 = cx[i + 1], z0 = cz[k], z1 = cz[k + 1];
                // None under a lawn or the tarmac of the strip: sheets a centimetre
                // apart flicker from across the district.
                const NyWall walk = nyWalk(b.zone, c, Vec3(x0, 0, z0));
                SimpleMeshData& pave = out.skin[(int)walk.skin];
                auto lay = [&](const NyRect& p) { quad(pave, Vec3(p.x0, c.y, p.z1), Vec3(p.x1, c.y, p.z1), Vec3(p.x1, c.y, p.z0), Vec3(p.x0, c.y, p.z0), walk.tint); };
                hill.from(walk.skin, Raising::Ground);
                for (const NyRect& p : nyWithout({ x0, z0, x1, z1 }, holes)) {
                    if (houses.empty()) { lay(p); continue; }
                    // On a hill the sheet follows the street, and lies level inside a house.
                    for (const NyRect& q : nyWithout(p, houses)) lay(q);
                }
            }
        for (const NyRelief::Lot* l : lots) {
            const NyRect& r = l->at;
            hill.from(NySkin::Pavement, Raising::House, l->y);
            quad(out.skin[(int)NySkin::Pavement], Vec3(r.x0, c.y, r.z1), Vec3(r.x1, c.y, r.z1), Vec3(r.x1, c.y, r.z0), Vec3(r.x0, c.y, r.z0), Vec3(.30f, .30f, .29f));
        }
    }
    for (const NyBox& x : b.boxes) {
        if (!x.drawn) continue;
        SimpleMeshData& m = out.skin[(int)x.skin];
        const NyRelief::Lot* lot = lots.empty() ? nullptr : NyRelief::holds(x.center - Vec3(0, x.half.y, 0));
        const Raising::How how = lot ? Raising::House : Raising::Loose;
        const float level = lot ? lot->y : 0.0f;
        hill.from(x.skin, how, level);
        if (x.round) { drum(m, x.center, x.half.x, x.half.y, 1.1f, x.tint); continue; }
        if (x.fence) {
            const bool alongX = x.half.x > x.half.z;
            const float len = alongX ? x.half.x : x.half.z, y0 = x.center.y - x.half.y, y1 = x.center.y + x.half.y;
            const Vec3 along = alongX ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
            const Vec3 c(x.center.x, 0, x.center.z);
            for (float y : { y0 + 0.14f, y1 - 0.05f })
                box(m, c + Vec3(0, y, 0), along * len + Vec3(0.02f, 0.022f, 0.02f), x.tint);
            for (float s = -len; s <= len; s += 2.4f)
                box(m, c + along * s + Vec3(0, 0.5f * (y0 + y1), 0), Vec3(0.04f, 0.5f * (y1 - y0) + 0.04f, 0.04f), x.tint);
            for (float s = -len + 0.2f; s < len; s += 0.2f)
                box(m, c + along * s + Vec3(0, 0.5f * (y0 + y1), 0), Vec3(0.009f, 0.5f * (y1 - y0) - 0.06f, 0.009f), x.tint);
            continue;
        }
        const bool flat = x.skin == NySkin::Pavement || x.skin == NySkin::Asphalt || x.skin == NySkin::Grass || x.skin == NySkin::Hexes || x.skin == NySkin::BrickPave || x.skin == NySkin::Sand;
        if (flat) {
            const float y = x.center.y + x.half.y;
            const float X0 = x.center.x - x.half.x, X1 = x.center.x + x.half.x;
            const float Z0 = x.center.z - x.half.z, Z1 = x.center.z + x.half.z;
            quad(m, Vec3(X0, y, Z1), Vec3(X1, y, Z1), Vec3(X1, y, Z0), Vec3(X0, y, Z0),
                 nyBase(x.skin) == NySkin::Pavement ? x.tint * 0.38f : x.tint);
            continue;
        }
        // A flat roof is felt under tar, whatever the walls are.
        const bool felt = x.roof && x.half.x > 1.0f && x.half.z > 1.0f;
        const NyWall top = nyRoof(x);
        if (felt) hill.from(top.skin, how, level);
        box(m, x.center, x.half, x.tint, felt ? &top.tint : nullptr, felt ? &out.skin[(int)top.skin] : nullptr);
    }
    // Lamp posts: a tapering mast and the arm that reaches over the road.
    for (const CityLamp& l : b.lamps) {
        SimpleMeshData& m = out.skin[(int)NySkin::Ironwork];
        const Vec3 col(.10f, .12f, .12f), foot(l.pos.x, 0, l.pos.z);
        const float land = Land::streetAt(l.pos.x, l.pos.z);
        hill.from(NySkin::Ironwork, Raising::House, land);
        out.own(foot, [&] {
            box(out.glow, l.pos + Vec3(0, land, 0), Vec3(0.16f, 0.10f, 0.16f), l.color);
            if (l.pos.y < 5.0f) return;                  // the short ones are lanterns, in the near half
            beam(m, foot, foot + Vec3(0, l.pos.y + 0.5f, 0), 0.075f, col);
            box(m, foot + Vec3(0, 0.35f, 0), Vec3(0.17f, 0.35f, 0.17f), col);
        });
    }
    hill.from(NySkin::Ironwork, Raising::Ground);
    hill.from(NySkin::TreadPlate, Raising::Ground);
    for (const NyHatch& h : nyHatches(b)) {
        box(out.skin[(int)NySkin::Ironwork], h.at, h.side * .80f + h.aside * .62f + Vec3(0, .008f, 0), Vec3(.05f, .05f, .052f));
        for (float s : { -.375f, .375f })
            box(out.skin[(int)NySkin::TreadPlate], h.at + h.side * s, h.side * .368f + h.aside * .56f + Vec3(0, .016f, 0), Vec3(h.worn, h.worn * .97f, h.worn * .94f));
    }
    CityBatches panes;
    std::vector<std::pair<size_t, float>> storeys;           // the first corner of each front, and its level
    int n = id * 64;
    int house = id;
    for (const CityFacade& f : b.facades) {
        const size_t from = panes.glass.verts.size();
        if (!lots.empty()) storeys.push_back({ from, levelOf(f) });
        CityRender::bakeFacade(panes, f, ++n, CityRender::Part::Glass);
        // The tile here is the plate glass of a shop. A flat has sashes, which ground.hlsl
        // draws where the mark of a home (2) is 2.2 and up; the rest is the house's paint.
        const float look = 2.20f + .04f * (float)((++house * 7) % 8);
        for (size_t v = from; v < panes.glass.verts.size(); ++v)
            if (std::fabs(panes.glass.verts[v].col.z * 16.0f - 2.0f) < .1f) panes.glass.verts[v].col.z = look / 16.0f;
    }
    NyGrime grime(out.dirt);
    grime.block(b, edges, holes, panes.glass);
    layGrime(out, [&](const Vec3& p) {
        for (const NyRect& h : holes) if (p.x > h.x0 && p.x < h.x1 && p.z > h.z0 && p.z < h.z1) return true;
        for (const NyBox& x : b.boxes)
            if (x.solid && std::fabs(p.x - x.center.x) < x.half.x && std::fabs(p.y - x.center.y) < x.half.y && std::fabs(p.z - x.center.z) < x.half.z) return true;
        return false;
    });
    // From here on it is on the hill.
    hill.lift(out);
    liftDirt(out.dirt);
    for (size_t i = 0; i < storeys.size(); ++i) {
        const size_t end = i + 1 < storeys.size() ? storeys[i + 1].first : panes.glass.verts.size();
        for (size_t v = storeys[i].first; v < end; ++v) panes.glass.verts[v].pos.y += storeys[i].second;
    }
    // The foot of a house whose pavement falls away from its door.
    for (const NyRelief::Lot* l : lots) {
        const float deep = l->y - l->low + 0.12f;
        if (deep < 0.14f) continue;
        const NyRect& r = l->at;
        box(out.skin[(int)NySkin::Stone], Vec3(0.5f * (r.x0 + r.x1), l->y - 0.5f * deep + 0.01f, 0.5f * (r.z0 + r.z1)),
            Vec3(0.5f * (r.x1 - r.x0) + 0.02f, 0.5f * deep, 0.5f * (r.z1 - r.z0) + 0.02f), Vec3(.24f, .235f, .22f));
    }
    out.glass = std::move(panes.glass);
    out.bound();
}

void NewYorkRender::bakeNear(const NyBlock& b, int id, CityBatches& out) {
    int n = id * 64;
    // Whatever one call adds goes up with the ground under what it was made for.
    SimpleMeshData* const all[] = { &out.masonry, &out.glass, &out.oak, &out.iron, &out.fabric, &out.timber, &out.hardware, &out.signs, &out.directions, &out.lenses };
    auto raised = [&](float by, auto&& bake) {
        size_t from[10], front = out.shopfronts.size();
        for (int i = 0; i < 10; ++i) from[i] = all[i]->verts.size();
        bake();
        for (int i = 0; i < 10; ++i) NyRelief::raise(*all[i], from[i], by);
        for (; front < out.shopfronts.size(); ++front) out.shopfronts[front].y += by;
    };
    for (const CityFacade& f : b.facades) raised(levelOf(f), [&] { CityRender::bakeFacade(out, f, ++n, CityRender::Part::Relief); });
    for (const CityFixture& f : b.fixtures) raised(NyRelief::datum(f.base), [&] {
        if (f.kind == FixtureKind::Hydrant || f.kind == FixtureKind::Bin) out.own(f.base, [&] { CityRender::bakeFixture(out, f); });
        else CityRender::bakeFixture(out, f);
    });
    for (const CityLamp& l : b.lamps) if (l.pos.y < 5.0f) raised(Land::streetAt(l.pos.x, l.pos.z), [&] { out.own(Vec3(l.pos.x, 0, l.pos.z), [&] { CityRender::bakeLantern(out, l); }); });
}

// ================================ loading ====================================
NewYorkRender::~NewYorkRender() { release(); }

void NewYorkRender::release() {
    {
        std::lock_guard<std::mutex> g(m_lock);
        m_quit = true;
        m_queue.clear();
    }
    m_wake.notify_all();
    for (std::thread& t : m_threads) t.join();
    m_threads.clear();
    m_quit = false;
    for (auto& n : m_near) n->render.release();
    m_near.clear();
    auto drop = [](Chunk& c) {
        for (GpuMesh& m : c.mesh) m.release();
        c.whole.release();
        c.panes.release();
        c.grime.release();
        c.lines.release();
        c.lenses.release();
    };
    for (Chunk& c : m_chunks) drop(c);
    for (Moving& m : m_moving) drop(m.mesh);
    m_moving.clear();
    m_chunks.clear();
    m_signs.clear();
}

void bakeNyGround(const std::vector<NyRect>& cuts, SimpleMeshData& sheet) {
    const Vec3 grey(0.30f, 0.30f, 0.29f);
    auto lay = [&](const NyRect& r, float y) {
        nymesh::quad(sheet, Vec3(r.x0, y, r.z1), Vec3(r.x1, y, r.z1), Vec3(r.x1, y, r.z0), Vec3(r.x0, y, r.z0), grey);
    };
    auto squares = [&](const NyRect& all, auto&& each) {
        for (float x = all.x0; x < all.x1; x += 400.0f)
            for (float z = all.z0; z < all.z1; z += 400.0f)
                each(NyRect{ x, z, std::min(x + 400.0f, all.x1), std::min(z + 400.0f, all.z1) });
    };
    const std::vector<NyRect> land = NewYork::land();
    for (const NyRect& l : land)
        squares(l, [&](const NyRect& q) { for (const NyRect& r : nyWithout(q, cuts)) lay(r, -0.03f); });
    squares({ ny::kShoreX, -2000.0f, kings::kEastX, 2000.0f }, [&](const NyRect& q) { for (const NyRect& r : nyWithout(q, land)) lay(r, -11.3f); });
}

// Ground: it takes shadows and casts none.
static bool lies(NySkin s) {
    return nyBase(s) == NySkin::Pavement || s == NySkin::Grass || s == NySkin::Sand || s == NySkin::WetSand || s == NySkin::RoadSlab;
}

bool NewYorkRender::uploadChunk(Renderer& gfx, Chunk& c) {
    bool ok = true;
    for (SimpleVertex& v : c.skin[(int)NySkin::Ironwork].verts) v.col = v.col * Vec3(1.28f, 1.0f, .64f);      // black under a blue sky is navy: the paint is a warm one
    auto send = [&](GpuMesh& to, SimpleMeshData& from) {
        if (!from.idx.empty()) {
            to = gfx.createSimpleMesh(from.verts, from.idx);
            ok = ok && to.vb && to.ib;
        }
        SimpleMeshData().verts.swap(from.verts);
        SimpleMeshData().idx.swap(from.idx);
    };
    std::vector<Renderer::SimplePiece> pieces;
    for (int flat = 0; flat < 2; ++flat)
        for (int i = 0; i < (int)NySkin::Count; ++i)
            if (lies((NySkin)i) == (flat == 1)) pieces.push_back({ &c.skin[i].verts, &c.skin[i].idx, &c.mesh[i] });
    c.whole = gfx.createSimplePieces(pieces);
    c.worn.clear(); c.standing = 0;
    for (int i = 0; i < (int)NySkin::Count; ++i) {
        ok = ok && (c.skin[i].idx.empty() || c.mesh[i].vb);
        if (c.mesh[i].vb) c.worn.push_back((uint8_t)i);
        if (!lies((NySkin)i)) c.standing += c.mesh[i].indexCount;
        c.skin[i] = SimpleMeshData();
    }
    static_assert((int)NySkin::Count <= 256, "worn holds a kind in a byte");
    send(c.panes, c.glass);
    send(c.lines, c.paint);
    send(c.lenses, c.glow);
    send(c.grime, c.dirt);
    return ok;
}

// The brick tile is a red one. Houses are tinted with that in mind (kBrickTint), the big
// buildings by the colour of brick itself, and came out red twice over. A tint redder than
// the houses wear is brought to theirs; one with next to no green is paint and stays.
static Vec3 overBrick(const Vec3& c) {
    const float red = c.x / std::max(c.y, .01f);
    if (red > 6.0f) return c;
    Vec3 t = lerp(c, Vec3(.86f, .62f, .56f) * c.x, .85f * saturate((red - 1.45f) / .9f));
    if (red > .9f) t.z = std::max(t.z, .80f * t.y);         // buff over red clay is orange
    return t;
}

bool NewYorkRender::create(Renderer& gfx, const NewYork& city, const RoadNet& net, const NyTiles& tiles, NyDetail& detail) {
    release();
    m_city = &city;
    m_tiles = tiles;
    m_blocks = city.allBlocks();
    const std::vector<const NyBlock*>& blocks = m_blocks;
    m_chunks.resize(blocks.size());
    {
        std::atomic<int> next{ 0 };
        std::vector<std::thread> pool;
        const unsigned n = std::min(6u, std::max(1u, std::thread::hardware_concurrency() / 2));
        for (unsigned t = 0; t < n; ++t)
            pool.emplace_back([&] {
                for (int i; (i = next.fetch_add(1)) < (int)blocks.size(); ) bakeFar(*blocks[(size_t)i], city.cuts(), net, i, m_chunks[(size_t)i]);
            });
        for (std::thread& t : pool) t.join();
    }
    for (Chunk& c : m_chunks) weather(c);
    {
        // The oil of the roads, by squares of 160 m.
        std::map<std::pair<int, int>, Chunk> squares;
        NyGrime::roads(net, [&](const Vec3& p) -> SimpleMeshData& { return squares[{ (int)std::floor(p.x / 160.0f), (int)std::floor(p.z / 160.0f) }].dirt; });
        for (auto& s : squares) { liftDirt(s.second.dirt); s.second.bound(); m_chunks.push_back(std::move(s.second)); }
    }
    bakeHighways(city.decks(), net, m_chunks);
    bakeBridge(city, m_chunks);
    for (NyPart& p : detail.parts) {
        Chunk c;
        static_cast<NyPart&>(c) = std::move(p);
        if (!c.glow.verts.empty() && !c.lit) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            for (const auto& v : c.glow.verts) {
                const Vec3 q = v.pos;
                lo = Vec3(std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z));
                hi = Vec3(std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z));
            }
            c.lit = nyIndoors(detail.rooms, lo) && nyIndoors(detail.rooms, hi);
        }
        size_t in = 0, asked = 0;
        for (const SimpleMeshData& m : c.skin)
            for (size_t i = 0; i < m.verts.size(); i += 5) { ++asked; in += nyIndoors(detail.rooms, m.verts[i].pos); }
        c.clean = asked && in * 10 > asked * 6;
        for (auto& v : c.skin[(int)NySkin::Brick].verts) v.col = overBrick(v.col);
        nySettle(c, c.clean);
        if (!c.clean) {
            weather(c);
            layGrime(c, [&](const Vec3& p) {
                for (const NyRect& h : city.cuts()) if (p.x > h.x0 && p.x < h.x1 && p.z > h.z0 && p.z < h.z1) return true;
                return nyIndoors(detail.rooms, p);
            });
        }
        if (NyRelief::on()) {                                // so far all was judged on the plan, where the rooms are
            NyRelief::lift(c.glass);
            for (int s = 0; s < NyPart::kSheets; ++s) {
                std::vector<uint32_t> went;                  // things to knock down keep their triangles, though some are cut in two
                NyRelief::lift(c.sheet(s), false, &went);
                if (!went.empty()) for (NyPart::Own& o : c.owned) if (o.sheet == s) {
                    const uint32_t end = went[(o.first + o.count) / 3];
                    o.first = went[o.first / 3]; o.count = end - o.first;
                }
            }
            liftDirt(c.dirt);
        }
        c.bound();
        m_chunks.push_back(std::move(c));
    }
    detail.parts.clear();
    {
        // Before the triangles leave for the card. A room's own glow stays in its room.
        std::vector<Vec3> known;
        for (const CityLamp& l : city.lamps()) known.push_back(l.pos + Vec3(0, Land::streetAt(l.pos.x, l.pos.z), 0));
        for (const CityLamp& l : detail.lamps) known.push_back(NyRelief::lifted(l.pos));
        for (const Chunk& c : m_chunks) {
            if (!c.lit) m_signs.gather(c.glow, known);
            m_signs.gatherWindows(c.glass);
        }
        m_signs.finish();
    }
    m_stats = Stats{};
    m_stats.chunks = (int)m_chunks.size();
    for (Chunk& c : m_chunks) {
        m_stats.farTris += c.tris();
        if (!uploadChunk(gfx, c)) { release(); return false; }
    }
    for (int i = 0; i < 2; ++i) m_threads.emplace_back([this] { worker(); });
    return true;
}

int NewYorkRender::addModel(Renderer& gfx, NyPart&& part) {
    Moving m;
    static_cast<NyPart&>(m.mesh) = std::move(part);
    m.mesh.bound();
    if (!uploadChunk(gfx, m.mesh)) return -1;
    m_moving.push_back(std::move(m));
    return (int)m_moving.size() - 1;
}
void NewYorkRender::place(int model, const std::vector<Mat4>& at, bool plan) {
    if (model < 0 || model >= (int)m_moving.size()) return;
    Moving& m = m_moving[(size_t)model];
    m.at = at;
    if (!plan || !NyRelief::on()) return;
    const Vec3 mid = (m.mesh.lo + m.mesh.hi) * 0.5f;       // some are made where they stand, their matrix says nothing
    for (Mat4& a : m.at) a.m[3][1] += NyRelief::datum(transformPoint(a, mid));
}

void NewYorkRender::hide(const Vec3& foot, bool on) {
    m_hidden.erase(std::remove_if(m_hidden.begin(), m_hidden.end(), [&](const Vec3& f) { return sameFoot(f, foot); }), m_hidden.end());
    if (on) m_hidden.push_back(foot);
    for (Chunk& c : m_chunks)
        for (const NyPart::Own& o : c.owned) if (sameFoot(o.foot, foot)) {
            GpuMesh& m = c.meshOf(o.sheet);
            m.gap(m.first + o.first, o.count, on);
            if (o.sheet < (int)NySkin::Count) c.whole.gap(m.first + o.first, o.count, on);      // the depth and the shadows are drawn from here
        }
    for (const auto& n : m_near) if (n->state == 2) n->render.hide(foot, on);
}

void NewYorkRender::drawOwned(Renderer& gfx, const Vec3& foot, const Mat4& moved, bool depthOnly) const {
    for (const Chunk& c : m_chunks) {
        if (c.owned.empty() || foot.x < c.lo.x - 1 || foot.x > c.hi.x + 1 || foot.z < c.lo.z - 1 || foot.z > c.hi.z + 1) continue;
        for (const NyPart::Own& o : c.owned) {
            if (o.sheet >= (int)NySkin::Count || !sameFoot(o.foot, foot)) continue;       // its light is out
            if (!depthOnly) { gfx.setMaterial(nyMaterial((NySkin)o.sheet)); gfx.setSurface(m_tiles.skin[o.sheet]); }
            gfx.drawStatic(c.mesh[o.sheet].part(c.mesh[o.sheet].first + o.first, o.count), moved, Vec3(1), depthOnly);
        }
    }
}

void NewYorkRender::worker() {
    for (;;) {
        std::shared_ptr<Near> job;
        {
            std::unique_lock<std::mutex> g(m_lock);
            m_wake.wait(g, [this] { return m_quit || !m_queue.empty(); });
            if (m_quit) return;
            job = m_queue.front();
            m_queue.erase(m_queue.begin());
        }
        bakeNear(*m_blocks[(size_t)job->block], job->block, job->data);
        job->state = 1;
    }
}

void NewYorkRender::update(Renderer& gfx, const Vec3& eye, bool wait) {
    if (!m_city) return;
    m_stats.passDraws = m_passDraws; m_stats.cpuMs = m_cpuMs;
    m_passDraws = 0; m_cpuMs = 0;
    const NewYorkSettings& cfg = m_city->cfg;
    const std::vector<const NyBlock*>& blocks = m_blocks;
    for (size_t i = 0; i < m_near.size(); ) {
        Near& n = *m_near[i];
        if (n.state != 0 && blocks[(size_t)n.block]->away(eye) > cfg.nearDrop) {
            n.render.release();
            m_near.erase(m_near.begin() + (std::ptrdiff_t)i);
        } else ++i;
    }
    std::vector<std::pair<float, int>> want;
    for (int i = 0; i < (int)blocks.size(); ++i) {
        const float d = blocks[(size_t)i]->away(eye);
        if (d > cfg.nearLoad) continue;
        bool have = false;
        for (const auto& n : m_near) have = have || n->block == i;
        if (!have) want.push_back({ d, i });
    }
    if (!want.empty()) {
        std::sort(want.begin(), want.end());
        {
            std::lock_guard<std::mutex> g(m_lock);
            for (const auto& w : want) {
                auto n = std::make_shared<Near>();
                n->block = w.second;
                m_near.push_back(n);
                m_queue.push_back(n);
            }
        }
        m_wake.notify_all();
    }
    for (const auto& n : m_near) {
        while (wait && n->state == 0) std::this_thread::yield();
        if (n->state != 1) continue;
        CityBatches& d = n->data;
        for (const SimpleMeshData* m : { &d.masonry, &d.oak, &d.iron, &d.fabric, &d.timber, &d.hardware, &d.signs, &d.directions, &d.lenses })
            n->tris += m->idx.size() / 3;
        n->render.upload(gfx, d, m_tiles.city);
        for (const Vec3& f : m_hidden) n->render.hide(f, true);
        n->data = CityBatches{};
        n->state = 2;
        if (!wait) break;                 // one a frame
    }
}

void NewYorkRender::draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim) {
    if (!m_city) return;
    const auto began = std::chrono::steady_clock::now();
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    const Frustum view(gfx.passViewProj());
    const std::vector<const NyBlock*>& blocks = m_blocks;
    struct Seen { const Chunk* c; const Mat4* at; };
    static thread_local std::vector<Seen> seen;
    static const Mat4 still = Mat4::identity();
    seen.clear();
    for (int i = 0; i < (int)m_chunks.size(); ++i) {
        const Chunk& c = m_chunks[(size_t)i];
        if (shadow || c.range > 0.0f) {
            const float dx = std::max(std::max(c.lo.x - eye.x, eye.x - c.hi.x), 0.0f);
            const float dz = std::max(std::max(c.lo.z - eye.z, eye.z - c.hi.z), 0.0f);
            float far_ = c.range > 0.0f ? c.range : 1e9f;
            if (shadow) far_ = std::min(c.range > 0.0f ? 0.6f * c.range : far_, m_city->cfg.shadowFar);
            if (dx * dx + dz * dz > far_ * far_) continue;
        }
        if (view.sees(c.lo, c.hi)) seen.push_back({ &c, &still });
    }
    for (const Moving& m : m_moving) {
        const Vec3 mid = (m.mesh.lo + m.mesh.hi) * 0.5f;
        const float r = 0.5f * length(m.mesh.hi - m.mesh.lo);
        for (const Mat4& at : m.at) {
            const Vec3 c = transformPoint(at, mid);
            const float away = std::max(lengthXZ(c - eye) - r, 0.0f);
            if (m.mesh.range > 0.0f && away > m.mesh.range) continue;
            if (shadow && away > 0.6f * m_city->cfg.shadowFar) continue;
            if (view.sees(c - Vec3(r, r, r), c + Vec3(r, r, r))) seen.push_back({ &m.mesh, &at });
        }
    }
    int draws = 0;
    // By material, so a surface is bound once for the whole city. Sorted by what each chunk has:
    // to ask every chunk for every kind, in every pass, is a hundred thousand questions a frame.
    static thread_local std::vector<Seen> of[(int)NySkin::Count];
    for (auto& list : of) list.clear();
    if (depthOnly) {                                          // no material: a piece of the city is one mesh
        for (const Seen& i : seen) {
            GpuMesh m = i.c->whole;
            if (shadow) m.indexCount = i.c->standing;
            if (m.vb && m.indexCount) { gfx.drawStatic(m, *i.at, Vec3(1), true); ++draws; }
        }
    } else for (const Seen& i : seen) for (uint8_t s : i.c->worn) of[s].push_back(i);
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        if (of[s].empty()) continue;
        gfx.setMaterial(nyMaterial((NySkin)s));
        gfx.setSurface(m_tiles.skin[plainTiles ? (int)nyBase((NySkin)s) : s]);
        for (const Seen& i : of[s]) gfx.drawStatic(i.c->mesh[s], *i.at, Vec3(1), false);
        draws += (int)of[s].size();
    }
    if (!shadow) {
        if (!depthOnly) {
            Material glazing;
            glazing.roughness = .14f;
            glazing.reflectance = .72f;
            glazing.emissive = m_tiles.city.windows && m_tiles.city.windows->valid() ? lampDim : 0.0f;
            gfx.setMaterial(glazing);
            gfx.setSurface(m_tiles.city.windows && m_tiles.city.windows->valid() ? m_tiles.city.windows : nullptr);
        }
        gfx.setDecal(true);
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->panes;
            if (m.vb) { gfx.drawStatic(m, *i.at, Vec3(1), depthOnly); ++draws; }
        }
        if (!depthOnly) {
            Material p;
            p.roughness = 0.62f;
            p.detail = Detail::Concrete;
            p.detailStrength = 0.15f;
            gfx.setMaterial(p);
            gfx.setSurface(m_tiles.skin[(int)NySkin::Asphalt]);
        }
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->lines;
            if (m.vb) { gfx.drawStatic(m, *i.at, Vec3(1), depthOnly); ++draws; }
        }
        gfx.setDecal(false);
    }
    if (!shadow) {
        if (!depthOnly) {
            Material m;
            m.roughness = 0.35f;
            m.emissive = 0.2f + 26.0f * lampDim;
            gfx.setMaterial(m);
            gfx.setSurface(nullptr);
        }
        bool bright = false;
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->lenses;
            if (!m.vb) continue;
            if (!depthOnly && i.c->lit != bright) {
                bright = i.c->lit;
                Material l;
                l.roughness = 0.35f;
                l.emissive = 0.2f + (bright ? 7.0f : 26.0f * lampDim);        // seen from a metre off, not across a street
                gfx.setMaterial(l);
            }
            gfx.drawStatic(m, *i.at, Vec3(1), depthOnly);
            ++draws;
        }
    }
    int nearDrawn = 0;
    size_t nearTris = 0;
    for (const auto& n : m_near) {
        if (n->state != 2) continue;
        const NyBlock& b = *blocks[(size_t)n->block];
        if (shadow && b.away(eye) > 0.5f * m_city->cfg.shadowFar) continue;
        if (!view.sees(Vec3(b.px0 - 2, -1, b.pz0 - 2), Vec3(b.px1 + 2, b.top + 3 + (NyRelief::raised(b.centre(), 60.0f) ? 10.0f : 0.0f), b.pz1 + 2))) continue;
        n->render.draw(gfx, depthOnly, lampDim);
        ++nearDrawn;
        nearTris += n->tris;
    }
    if (!depthOnly) {
        static thread_local std::vector<const GpuMesh*> lies;
        lies.clear();
        for (const Seen& i : seen) {
            const float dx = std::max(std::max(i.c->lo.x - eye.x, eye.x - i.c->hi.x), 0.0f), dz = std::max(std::max(i.c->lo.z - eye.z, eye.z - i.c->hi.z), 0.0f);
            if (i.c->grime.vb && dx * dx + dz * dz < 150.0f * 150.0f) lies.push_back(&i.c->grime);
        }
        gfx.drawGrime(lies, dirt);
        draws += (int)lies.size();
        gfx.setSurface(nullptr);
        m_stats.drawn = (int)seen.size();
        m_stats.nearBlocks = nearDrawn;
        m_stats.nearTris = nearTris;
        m_stats.draws = draws;
        // How many draws there would be with the eight first materials only.
        if (!depthOnly) {
            m_stats.asBases = 0;
            for (const Seen& i : seen) {
                uint32_t bases = 0;
                int own = 0;
                for (uint8_t s : i.c->worn) { bases |= 1u << (int)nyBase((NySkin)s); ++own; }
                for (; bases; bases &= bases - 1) --own;
                m_stats.asBases += own;                       // the draws the many kinds have added
            }
        }
    }
    m_passDraws += draws;
    m_cpuMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
}

void NewYorkRender::addShopLight(Renderer& gfx, const Vec3& eye, float lampDim) const {
    const Near* best = nullptr;
    float d = 20.0f;
    for (const auto& n : m_near) {
        const float a = m_blocks[(size_t)n->block]->away(eye);
        if (n->state == 2 && a < d) { d = a; best = n.get(); }
    }
    if (best) best->render.addShopLight(gfx, eye, lampDim);
}

int NewYorkRender::addSignLights(Renderer& gfx, const Vec3& eye, const Vec3& ahead, float lampDim, int most) const {
    if (lampDim < 0.02f || most <= 0) return 0;
    static thread_local std::vector<SignLightPick> picks;
    // A ray that bounces finds the windows by itself: they are large, and it is their light it brings.
    m_signs.pick(eye, ahead, (size_t)most, !gfx.rays().bounce || !gfx.raysOn(), picks);
    int n = 0;
    for (const SignLightPick& k : picks) {
        const SignLight& s = k.lamp;
        PunctualLight l;
        const float top = std::max(std::max(s.light.x, s.light.y), std::max(s.light.z, 1e-5f));
        l.position = s.pos + s.out * 0.12f;
        l.direction = s.out;
        l.color = s.light * (1.0f / top);
        // An eye in coloured light takes much of the colour for white. The picture has no such eye.
        const float grey = 0.2126f * l.color.x + 0.7152f * l.color.y + 0.0722f * l.color.z;
        l.color = lerp(l.color, Vec3(grey, grey, grey), s.window ? 0.0f : 0.45f);
        l.intensity = top * (s.window ? SignLights::kWindow : SignLights::kGlow) * lampDim * k.share;
        l.range = SignLights::reach(s);
        l.sourceRadius = s.radius;
        l.outerDeg = 89.0f; l.innerDeg = 12.0f;
        l.castsShadow = false;                       // rays give it one; a map each would cost more than the light
        if (!gfx.addLight(l)) break;
        ++n;
    }
    return n;
}

} // namespace pm
