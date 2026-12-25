// The same six streets on ten days of the year, side by side: build_ny/seasons/look_<day>.bmp.
//   ny_seasons_view.exe [name | all] [full | cost]    full: six large pictures as well; cost: none, but who eats what
#include "city_events_town.h"
#include "../src/world/CityRender.h"
#include "../src/world/NySeasons.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
// CityRender is linked for the shape of its facades; nothing here draws with it.
namespace pm {
bool Renderer::addLight(const PunctualLight&) { return false; }
GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>&, const std::vector<uint32_t>&) { return {}; }
void GpuMesh::release() {}
void Renderer::drawStatic(const GpuMesh&, const Mat4&, const Vec3&, bool, float) {}
}
using namespace pm;
#include "ny_seasons_cars.h"

struct Look { const char* name; Vec3 eye, at; float fov; };
static std::vector<uint8_t> readBmp(const char* f) {
    std::vector<uint8_t> v((size_t)1280 * 720 * 3);
    FILE* i = nullptr;
    if (fopen_s(&i, f, "rb") || !i) return v;
    fseek(i, 54, SEEK_SET); fread(v.data(), 1, v.size(), i); fclose(i);
    return v;
}
static void sheet(const std::vector<std::string>& in, const char* out) {
    // Two by three, each at half its size, four dots to one.
    const int W = 1280, H = 1080;
    std::vector<uint8_t> px((size_t)W * H * 3);
    for (size_t n = 0; n < in.size(); ++n) {
        const std::vector<uint8_t> a = readBmp(in[n].c_str());
        const int ox = (int)(n % 2) * 640, oy = (2 - (int)(n / 2)) * 360;
        for (int y = 0; y < 360; ++y) for (int x = 0; x < 640; ++x) for (int c = 0; c < 3; ++c) {
            int s = 0; for (int j = 0; j < 4; ++j) s += a[(size_t)(((2 * y + j / 2) * 1280 + 2 * x + j % 2) * 3 + c)];
            px[(size_t)(((oy + y) * W + ox + x) * 3 + c)] = (uint8_t)(s / 4);
        }
    }
    FILE* o = nullptr; if (fopen_s(&o, out, "wb") || !o) return;
    uint8_t h[54] = { 'B', 'M' };
    const uint32_t size = 54 + (uint32_t)px.size(), off = 54, info = 40;
    const int32_t w = W, hh = H;
    const uint16_t one = 1, bits = 24;
    memcpy(h + 2, &size, 4);
    memcpy(h + 10, &off, 4);
    memcpy(h + 14, &info, 4);
    memcpy(h + 18, &w, 4);
    memcpy(h + 22, &hh, 4);
    memcpy(h + 26, &one, 2);
    memcpy(h + 28, &bits, 2);
    fwrite(h, 1, 54, o); fwrite(px.data(), 1, px.size(), o); fclose(o);
}

int main(int argc, char** argv) {
    static Town t; t.build();
    static NySeasons s; s.threaded = false;
    static KerbCars kerb; kerb.survey(t, s);
    s.init(t.city, t.net, t.d, t.tops);
    const SeasonSquare& r = s.squares().rink[0];
    const Look looks[6] = {
        { "brownstones", Vec3(-150, 1.7f, 794.2f), Vec3(-190, 3.0f, 796.4f), 62 },
        { "avenue",      Vec3(-334.6f, 1.9f, -58), Vec3(-333.4f, 3.6f, -18), 62 },
        { "tenements",   Vec3(330, 1.7f, -716.5f), Vec3(290, 3.4f, -719), 62 },
        { "the green",   r.p(-15, 4.6f, -19), r.p(1, 3.8f, 3), 66 },
        { "Kings",       Vec3(2262, 1.7f, 780), Vec3(2300, 3.0f, 779), 62 },
        { "wood houses", Vec3(2640, 1.7f, 452.2f), Vec3(2600, 2.2f, 457), 62 } };
    struct Day { const char* name; int day; float snow; };
    const Day days[] = { { "holiday", 352, 0 }, { "snow", 10, 1 },      { "lunar", 40, 0 },     { "blossom", 118, 0 },
                         { "colours", 170, 0 }, { "founding", 183, 0 }, { "harbour", 215, 0 },  { "pumpkins", 303, 0 },
                         { "title", 306, 0 },   { "harvest", 326, 0 },  { "newyear", 364, .5f } };
    // The city under each camera, once: walls with their windows, and everybody's parts.
    const bool cost = argc > 2 && !strcmp(argv[2], "cost");
    std::vector<std::vector<NyPart>> town(6);
    for (int l = 0; l < 6 && !cost; ++l) {
        t.around(town[(size_t)l], looks[l].eye, 95);
        // Its trees wear a round crown the year round; the season's are drawn below.
        SimpleMeshData& green = town[(size_t)l][0].of(NySkin::Grass);
        std::vector<uint32_t> low;
        for (size_t i = 0; i + 2 < green.idx.size(); i += 3)
            if (green.verts[green.idx[i]].pos.y < .8f)
                low.insert(low.end(), green.idx.begin() + (std::ptrdiff_t)i, green.idx.begin() + (std::ptrdiff_t)i + 3);
        green.idx.swap(low);
        NyPart q;
        CityBatches b; int id = 0;
        for (const NyBlock* k : t.city.allBlocks())
            if (k->away(looks[l].eye) < 95)
                for (const CityFacade& f : k->facades) CityRender::bakeFacade(b, f, ++id, CityRender::Part::All);
        q.of(NySkin::Stone) = std::move(b.masonry);
        q.of(NySkin::Metal) = std::move(b.iron);
        q.of(NySkin::Plaster) = std::move(b.fabric);
        q.of(NySkin::Wood) = std::move(b.oak);
        q.glass = std::move(b.glass);
        town[(size_t)l].push_back(std::move(q));
    }
    for (const Day& d : days) {
        if (argc > 1 && strcmp(argv[1], d.name) && strcmp(argv[1], "all")) continue;
        std::vector<std::string> files;
        std::vector<std::thread> pens;
        for (int l = 0; l < 6; ++l) {
            SeasonFeed f;
            f.day = d.day;
            f.hour = 15;
            f.eye = looks[l].eye;
            f.fwd = normalize(looks[l].at - looks[l].eye);
            f.snow = d.snow;
            f.warm = -2;
            s.settle(f);
            std::vector<NyPart> all = town[(size_t)l];
            kerb.at(f.eye, f.fwd, d.day, f.hour, s.cap(), 1 / 30.0f, 40);
            kerb.show(all, f.eye, 95);
            size_t tris = 0, drawnTris = 0; int patches = 0, seen = 0, drawnCalls = 0;
            s.each([&](const SeasonPatch& p) {
                NyPart q = p.part;
                if (p.drop != 0) {
                    for (SimpleMeshData& m : q.skin)
                        for (SimpleVertex& v : m.verts) v.pos.y -= p.drop;
                }
                all.push_back(std::move(q));
                tris += p.part.tris();
                ++patches;
                const Vec3 mid = (p.lo + p.hi) * .5f, to = mid - f.eye;
                const float big = length(p.hi - mid), d = length(to), dx = std::max(std::max(p.lo.x - f.eye.x, f.eye.x - p.hi.x), 0.0f),
                            dz = std::max(std::max(p.lo.z - f.eye.z, f.eye.z - p.hi.z), 0.0f);
                if (dx * dx + dz * dz > p.range * p.range || (d > big && std::acos(clampf(dot(to, f.fwd) / d, -1, 1)) > .82f + std::asin(big / d)))
                    return;
                drawnTris += p.part.tris();
                ++seen;
                for (const SimpleMeshData& m : p.part.skin) drawnCalls += !m.idx.empty();
                drawnCalls += !p.part.paint.idx.empty();
                drawnCalls += !p.part.glass.idx.empty();
                drawnCalls += !p.part.glow.idx.empty();
            });
            printf("%-9s %-12s loaded %3d patches %7zu tris, in the picture %3d patches %4d draws %7zu tris\n", d.name, looks[l].name, patches, tris,
                   seen, drawnCalls, drawnTris);
            if (d.snow > 0)
                printf("          snow on %d cars, %zu tris, %.0f us\n", kerb.snow.stats().cars, kerb.snow.stats().tris,
                       kerb.snow.stats().microseconds);
            if (cost) {
                std::vector<std::pair<size_t, int>> by((size_t)kSeasonItems); std::vector<int> num((size_t)kSeasonItems);
                for (size_t i = 0; i < s.places().size(); ++i) {
                    const SeasonPlace& p = s.places()[i];
                    const SeasonLayer y = seasonMake(p.item).layer;
                    if (lengthXZ(p.pos - f.eye) > seasonRange(y) || !s.isUp((int)i)) continue;
                    NyPart one;
                    NyDetail o;
                    seasonBuild(p, one, o, d.day, lengthXZ(p.pos - f.eye) > 60);
                    by[(size_t)p.item].first += one.tris();
                    by[(size_t)p.item].second = (int)p.item;
                    ++num[(size_t)p.item];
                }
                std::sort(by.rbegin(), by.rend());
                for (int i = 0; i < 14 && by[(size_t)i].first; ++i)
                    printf("      %-22s %4d of them %7zu tris\n", seasonMake((SeasonItem)by[(size_t)i].second).name,
                           num[(size_t)by[(size_t)i].second], by[(size_t)i].first);
            }
            if (cost) continue;
            // Crowns as the season leaves them, and the ground white when it is.
            NyPart g; uint32_t rng = 5;
            auto crown = [&](const NyTree& tr) {
                if (lengthXZ(tr.pos - f.eye) > 95) return;
                const SeasonCrown c = seasonCrown(d.day, (uint32_t)tr.seed);
                for (int i = 0; i < (int)(260 * c.full); ++i) {
                    auto rnd = [&] { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 9) / 8388608.0f; };
                    const float a = 6.283f * rnd(), u = 2 * rnd() - 1, q = std::sqrt(1 - u * u) * tr.radius * .95f;
                    const Vec3 at = tr.pos + Vec3(q * std::sin(a), tr.height * .72f + u * tr.height * .27f, q * std::cos(a));
                    nymesh::box(g.of(NySkin::Plaster), at, Vec3(.13f, .10f, .13f), Vec3(.10f, .22f, .06f) * c.tint * (.8f + .4f * rnd()));
                }
            };
            for (const NyBlock* b : t.city.allBlocks()) for (const NyTree& tr : b->trees) crown(tr);
            for (const NyTree& tr : t.d.trees) crown(tr);
            if (d.snow > 0) nymesh::box(g.of(NySkin::Plaster), Vec3(f.eye.x, -.004f, f.eye.z), Vec3(95, .008f, 95), Vec3(.33f, .35f, .38f));
            all.push_back(std::move(g));
            const std::string name = std::string("build_ny/seasons/look_") + d.name + "_" + std::to_string(l) + ".bmp";
            // Drawing is the slow part and needs nothing of the plan: each picture on a thread of its own.
            pens.emplace_back([&looks, l, name, pic = std::move(all)] { nyPicture(pic, looks[l].eye, looks[l].at, looks[l].fov, name.c_str()); });
            files.push_back(name);
        }
        for (std::thread& p : pens) p.join();
        if (cost) continue;
        sheet(files, (std::string("build_ny/seasons/look_") + d.name + ".bmp").c_str());
        if (argc < 3) for (const std::string& n : files) remove(n.c_str());
    }
}
