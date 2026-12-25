// The people of the seasons. ny_seasons_life.exe poses|things|<nothing: the checks>
#include "../src/game/NySeasonsLife.h"
#include "../src/game/NySeasonsLifeStage.h"
#include "folk_draw.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace pm;

static NySeasonsThings gThings;
static NyEventThings   gEvents;
static FolkProps       gProps;
static FolkMesh        gMan, gWoman;

static void append(NyPart& to, const NyPart& from, const Mat4& at) {
    auto add = [&](SimpleMeshData& d, const SimpleMeshData& a) {
        const uint32_t b = (uint32_t)d.verts.size();
        for (SimpleVertex v : a.verts) {
            v.pos = transformPoint(at, v.pos);
            v.nrm = normalizeSafe(transformPoint(at, v.nrm) - transformPoint(at, Vec3()), Vec3(0, 1, 0));
            d.verts.push_back(v);
        }
        for (uint32_t i : a.idx) d.idx.push_back(b + i);
    };
    for (int k = 0; k < (int)NySkin::Count; ++k) add(to.skin[k], from.skin[k]);
    add(to.glow, from.glow);
}
// Somebody with all they hold, in the world.
static void figure(NyPart& to, const SeasonPerson& p, double seconds) {
    static const Vec3 coat[8] = { { .30f, .10f, .08f }, { .10f, .18f, .30f }, { .28f, .24f, .16f }, { .08f, .20f, .14f },
                                  { .36f, .28f, .10f }, { .20f, .10f, .24f }, { .16f, .16f, .18f }, { .40f, .36f, .30f } };
    FolkPose pose;
    std::vector<EventPiece> ev;
    std::vector<SeasonPieceAt> held;
    seasonPose(p, seconds, pose, ev, held);
    const Mat4 place = matFromQuatPos(Quat::rotY(p.body.yaw), p.body.pos);
    (p.body.seed & 1 ? gMan : gWoman).draw(to, pose, place, coat[(p.body.seed >> 3) & 7]);
    for (const EventPiece& e : ev) append(to, gEvents.models[(size_t)e.what].part, e.at * place);
    for (const SeasonPieceAt& e : held) append(to, gThings.models[(size_t)e.what].part, e.at * place);
    for (int i = 0; i < pose.items; ++i)
        append(to, gProps.models[(size_t)pose.item[i].prop].part, matFromQuatPos(pose.item[i].rot, pose.item[i].pos) * place);
}

static void sheet(const std::vector<SeasonPerson>& all, size_t from, const char* file) {
    NyPart part;
    for (size_t i = from; i < std::min(from + 12, all.size()); ++i) {
        SeasonPerson p = all[i];
        const int c = (int)(i - from) % 6, r = (int)(i - from) / 6;
        p.body.pos = p.body.pos + Vec3(1.9f * (float)c, r ? 0.0f : 2.9f, 0);
        p.body.yaw += .35f;
        figure(part, p, 12.3 + .37 * (double)i);
        nymesh::box(part.of(NySkin::Pavement), Vec3(1.9f * (float)c, (r ? 0.0f : 2.9f) - .03f, .2f), Vec3(.9f, .02f, .9f), Vec3(.40f, .40f, .40f));
    }
    nyPicture(std::vector<NyPart>{ part }, Vec3(6.6f, 4.3f, 11.6f), Vec3(4.75f, 2.55f, 0), 40.0f, file);
}

int main(int argc, char** argv) {
    if (!gMan.load("assets/character/ped_man/resident.mesh") || !gWoman.load("assets/character/ped_woman/resident.mesh")) {
        printf("no body to draw\n");
        return 1;
    }
    using S = SeasonPose;
    using T = SeasonThing;
    if (argc > 1 && !strcmp(argv[1], "poses")) {
        std::vector<SeasonPerson> all;
        const T with[] = { T::Count, T::Mug,   T::Parcel, T::PumpkinPail, T::HandLantern, T::ColourFlag, T::FirNetted, T::Songbook,
                           T::Count, T::Horn,  T::Count,  T::Count,       T::DragonPole,  T::Count,      T::Count,     T::Cup,
                           T::Bell,  T::Count, T::Count,  T::Count,       T::Count,       T::WaterGun,   T::PaintBrush };
        const T hats[] = { T::RedCap,    T::BobbleHat,   T::Earmuffs, T::Antlers,   T::PartyHat,  T::StarGlasses, T::StrawHat,
                           T::WitchHat,  T::PumpkinHead, T::CatEars,  T::SkullFace, T::PirateHat, T::Crown,       T::SpaceHelmet,
                           T::SharkHood, T::FoxFace,     T::TeamCap,  T::TurkeyHat, T::PaperCrown };
        const T cloaks[] = {
            T::GhostSheet, T::Cape, T::Bones, T::Wings, T::RobotBox, T::ScarfWorn, T::ColourCape, T::SwimRing, T::Apron, T::VoteSash
        };
        for (int i = 1; i < (int)S::Count; ++i) {
            SeasonPerson p;
            p.pose = (S)i;
            p.body.seed = 101 + 13 * (uint32_t)i;
            if (i < (int)(sizeof with / sizeof with[0])) p.hand = with[i];
            p.k = .55f; p.aim = Vec3(.2f, 2.3f, .5f);
            if (p.pose == S::Pat) p.aim = Vec3(0, .9f, .55f);
            if (p.pose >= S::Skate && p.pose <= S::Fallen) {
                p.skates = true;
                p.body.speed = 3;
                p.body.travel = .9f;
                p.body.pos.y = .06f;
                p.lean = .2f;
            }
            if (p.pose == S::Leap) p.hand = T::LeafArmful;
            all.push_back(p);
        }
        for (int i = 0; i < 19; ++i) {
            SeasonPerson p;
            p.body.seed = 7 + 9 * (uint32_t)i;
            p.hat = hats[i];
            if (i < 10) p.cloak = cloaks[i];
            if (i >= 5) p.body.scale = .72f;
            if (i == 0) { p.hand = T::PlateFull; }
            all.push_back(p);
        }
        // Two sheets at a time: a picture is a second of one core.
        std::atomic<size_t> next{ 0 };
        auto work = [&] {
            for (size_t s; (s = next++) * 12 < all.size();) {
                char n[80];
                snprintf(n, sizeof n, "build_ny/seasons/poses_%d.bmp", (int)s);
                sheet(all, s * 12, n);
            }
        };
        std::vector<std::thread> pool;
        for (int i = 0; i < 6; ++i) pool.emplace_back(work);
        for (std::thread& t : pool) t.join();
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "things")) {
        size_t sum = 0;
        for (int i = 0; i < kSeasonThings; ++i) {
            const size_t n = gThings.models[(size_t)i].part.tris();
            sum += n;
            printf("%d:%zu%s", i, n, i % 12 == 11 ? "\n" : "  ");
            if (!n) printf("(EMPTY) ");
        }
        printf("\n%zu in all\n", sum);
        std::atomic<int> next{ 0 };
        auto work = [&] {
            for (int s; (s = next++) * 24 < kSeasonThings;) {
                NyPart part;
                for (int i = s * 24; i < std::min(s * 24 + 24, kSeasonThings); ++i) {
                    Vec3 lo, hi;
                    gThings.models[(size_t)i].part.bounds(lo, hi);
                    const float k = 1.5f / std::max(.01f, std::max(hi.x - lo.x, std::max(hi.y - lo.y, .7f * (hi.z - lo.z))));
                    const int c = (i - s * 24) % 6, r = (i - s * 24) / 6;
                    Mat4 m = matFromQuatPos(Quat::rotY(.5f),
                                            Vec3(1.8f * (float)c, 1.8f * (float)(3 - r), 0) - rotate(Quat::rotY(.5f), (lo + hi) * .5f * k));
                    for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) m.m[a][b] *= k;
                    append(part, gThings.models[(size_t)i].part, m);
                }
                nymesh::box(part.of(NySkin::Pavement), Vec3(4.5f, 2.7f, -1.6f), Vec3(6, 4.4f, .02f), Vec3(.24f, .25f, .27f));
                char n[80]; snprintf(n, sizeof n, "build_ny/seasons/held_%d.bmp", s);
                nyPicture(std::vector<NyPart>{ part }, Vec3(4.5f, 3.4f, 13), Vec3(4.5f, 2.7f, 0), 34.0f, n);
            }
        };
        std::vector<std::thread> pool;
        for (int i = 0; i < 5; ++i) pool.emplace_back(work);
        for (std::thread& t : pool) t.join();
        return 0;
    }
    return 0;
}
