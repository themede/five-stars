// A catalogue: every thing the seasons are made of, one after another on a grey floor, as
// pictures. Prints what each costs. ny_seasons_things.exe [first] [count] [sheet per row]
#include "../src/world/NySeasons.h"
#include "ny_view.h"
#include <cstdio>
#include <cstdlib>
using namespace pm;

static Vec3 usual(SeasonItem i) {
    using I = SeasonItem;
    switch (i) {
    case I::LightString:
    case I::LightMotif:
    case I::LanternString:
    case I::BuntingAcross:
    case I::ColourAcross:
    case I::BannerAcross:
    case I::PennantAcross: return Vec3(8.4f, .9f, 0);
    case I::PostGarland: case I::PostFigure: case I::PostFlags: case I::ColourPost: case I::TeamPost: return Vec3(0, 7.2f, 0);
    case I::DoorWreath: case I::LeafWreath: return Vec3(.24f, 0, 0);
    case I::WallWreath: case I::Web: return Vec3(.9f, 0, 0);
    case I::ShopSwag: case I::ColourSwag: return Vec3(2.0f, 0, 0);
    case I::PaneBulbs: case I::WindowScene: return Vec3(1.3f, 1.6f, 0);
    case I::WindowCandles: case I::FlowerBox: case I::OpenWindow: case I::WindowFan: return Vec3(.55f, 1.55f, 0);
    case I::TrunkLights:
    case I::CrownLights:
    case I::CrownSnow:
    case I::CrownBlossom:
    case I::CrownLeaves:
    case I::TreeGhosts: return Vec3(1.7f, 5.5f, 0);
    case I::RoofSleigh: return Vec3(3.4f, 0, 0);
    case I::GreatTree: case I::GreatLights: return Vec3(0, 19, 0);
    case I::Rink: return Vec3(11, 0, 7);
    case I::FirLot: return Vec3(3.4f, 0, 0);
    case I::SingersSteps: return Vec3(1.4f, 0, 0);
    case I::Menorah: return Vec3(0, 2.6f, 0);
    case I::Kinara: return Vec3(0, 1.4f, 0);
    case I::GiftHeap: return Vec3(1, 0, 0);
    case I::KerbRidge: return Vec3(3.5f, .48f, .95f);
    case I::CornerHeap: return Vec3(1.1f, .9f, 0);
    case I::WallDrift: return Vec3(2, .3f, .8f);
    case I::SillSnow: return Vec3(3, 2.75f, 1.9f);
    case I::AwningSnow: return Vec3(1.6f, .54f, 1.04f);
    case I::CarSnow: return Vec3(.92f, 1.45f, 2.37f);
    case I::CapSnow: return Vec3(.9f, .12f, .3f);
    case I::Icicles: return Vec3(1.6f, .4f, 0);
    case I::Slush: return Vec3(1.6f, 0, 1);
    case I::Snowman: return Vec3(0, 1.55f, 0);
    case I::SledTrack: return Vec3(0, 0, 4);
    case I::SnowFort: return Vec3(1.5f, 0, 0);
    case I::PitTulips: return Vec3(.62f, 0, 0);
    case I::Petals: case I::LeafCarpet: return Vec3(2, 0, 0);
    case I::WashLine: return Vec3(4.5f, 0, 0);
    case I::RowDaffodils: return Vec3(2.2f, 0, .7f);
    case I::HydrantOpen_: return Vec3(2, 0, 0);
    case I::RoofPool: return Vec3(1.9f, 0, 0);
    case I::PaddlePool: return Vec3(.95f, 0, 0);
    case I::DeckChairs: return Vec3(1.4f, 0, 0);
    case I::WindowFanCloth: return Vec3(.6f, 0, 0);
    case I::LongTable: return Vec3(2.7f, 0, 0);
    case I::BalloonArch: return Vec3(1.8f, 3.2f, 0);
    case I::LeafDrift: return Vec3(2.5f, .16f, .7f);
    case I::LeafHeap: return Vec3(1, .6f, 0);
    case I::LeafSacks: return Vec3(.9f, 0, 0);
    case I::CornSheaf: return Vec3(0, 2, 0);
    case I::PieTable: return Vec3(1.9f, 0, 0);
    case I::PumpkinPile: return Vec3(1.3f, 0, 0);
    case I::WallSpider: return Vec3(3, 0, 0);
    case I::WallBats: return Vec3(1.6f, 6, 0);
    case I::YardStones: return Vec3(1.2f, 0, 0);
    case I::StrawMan: return Vec3(0, 1.75f, 0);
    case I::LanternPair: case I::OrangeTubs: return Vec3(1.5f, 0, 0);
    case I::KnotBanner: return Vec3(.6f, 0, 0);
    case I::PaperDrift: return Vec3(1.6f, 0, 0);
    case I::BallMast: return Vec3(0, 16, 0);
    case I::YearFigures: return Vec3(2.8f, 1.8f, 0);
    case I::NightPens: return Vec3(3.4f, 0, 0);
    case I::PosterRow: return Vec3(1.6f, 1, 0);
    case I::YardSigns: return Vec3(.9f, 0, 0);
    case I::ColourSheet: case I::TeamSheet: return Vec3(1.3f, .9f, 0);
    case I::KerbPaint: return Vec3(3, 0, 0);
    case I::GiantCap: return Vec3(1.8f, 0, 0);
    default: return Vec3(1, 1, 1);
    }
}

int main(int argc, char** argv) {
    const int first = argc > 1 ? atoi(argv[1]) : 0, count = argc > 2 ? atoi(argv[2]) : kSeasonItems;
    // Things of like size share a sheet of twelve; each stands on a tile as large as itself.
    std::vector<int> items;
    for (int i = first; i < std::min(first + count, kSeasonItems); ++i) items.push_back(i);
    for (size_t at = 0; at < items.size(); at += 8) {
        NyPart part; NyDetail out;
        float x = 0, tall = 0;
        for (size_t q = at; q < std::min(at + 8, items.size()); ++q) {
            const SeasonItem i = (SeasonItem)items[q];
            const Vec3 size = usual(i);
            const SeasonRoom r = seasonMake(i).room(size);
            // Everything is brought to the same height or width, by moving nothing: the tile says how large it is.
            NyPart one; NyDetail o;
            SeasonPlace p; p.item = i; p.size = size; p.seed = 11 + (uint32_t)items[q]; p.pos = Vec3(0, 0, 0);
            seasonBuild(p, one, o, 352);
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            auto grow = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); } };
            for (const SimpleMeshData& m : one.skin) grow(m);
            grow(one.glow);
            // What the renderer of the trees draws: here it stands in as plain triangles.
            SimpleMeshData lying;
            for (const FallenVert& v : one.leaves.verts) {
                SimpleVertex w = {};
                w.pos = Vec3(v.pos[0], v.pos[1], v.pos[2]); w.nrm = Vec3((float)v.nrm[0], (float)v.nrm[1], (float)v.nrm[2]) * (1.0f / 127.0f);
                w.col = Vec3((float)(v.r * v.r), (float)(v.g * v.g), (float)(v.b * v.b)) * (1.0f / 65025.0f);
                lying.verts.push_back(w);
            }
            lying.idx = one.leaves.idx;
            grow(lying);
            printf("%3d %-22s %5zu tris  is %5.2f..%5.2f %5.2f..%5.2f %5.2f..%5.2f%s\n", items[q], seasonMake(i).name, one.tris(), lo.x, hi.x, lo.y,
                   hi.y, lo.z, hi.z,
                   lo.x < r.x0 - .25f || hi.x > r.x1 + .25f || lo.y < r.y0 - .25f || hi.y > r.y1 + .25f || lo.z < r.z0 - .25f || hi.z > r.z1 + .25f
                       ? "   OUT OF ITS ROOM"
                       : "");
            const float s = 2.6f / std::max(std::max(hi.x - lo.x, hi.y - lo.y), .5f * (hi.z - lo.z));
            const Vec3 mid((lo.x + hi.x) * .5f, lo.y, (lo.z + hi.z) * .5f), to(-(float)((q - at) % 4) * 3.0f, q - at < 4 ? 3.0f : 0.0f, 0);
            auto add = [&](SimpleMeshData& d, const SimpleMeshData& a) {
                const uint32_t b = (uint32_t)d.verts.size();
                for (SimpleVertex v : a.verts) {
                    v.pos = (v.pos - mid) * s + to;
                    d.verts.push_back(v);
                }
                for (uint32_t e : a.idx) d.idx.push_back(b + e);
            };
            for (int k = 0; k < (int)NySkin::Count; ++k) add(part.skin[k], one.skin[k]);
            add(part.glow, one.glow);
            add(part.skin[(int)NySkin::Plaster], lying);
            nymesh::box(part.of(NySkin::Pavement), to + Vec3(0, -.03f, 0), Vec3(1.4f, .02f, .9f), Vec3(.36f, .36f, .36f));
            nymesh::box(part.of(NySkin::Pavement), to + Vec3(0, 1.4f, -.95f), Vec3(1.45f, 1.45f, .02f), Vec3(.20f, .19f, .18f));
            x += 3; tall = std::max(tall, hi.y);
        }
        char name[80]; snprintf(name, sizeof name, "build_ny/seasons/things_%02d.bmp", (int)((size_t)first + at) / 8);
        nyPicture(std::vector<NyPart>{ part }, Vec3(-3.2f, 4.6f, 9.6f), Vec3(-4.5f, 2.75f, 0), 38.0f, name);
    }
}
