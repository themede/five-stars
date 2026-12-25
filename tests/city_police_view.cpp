// The services as they look: folk in a row in full dress, or a moment of the town.
//   city_police_view sheet            every dress and most of what they do
//   city_police_view beasts           the horses at a walk and a trot, the helicopter
//   city_police_view duty             walls of figures from policePose, checked, no picture
//   city_police_view after arrest|block|copter <seed> <hour> [back] [later]
//   city_police_view town <scene> <seed> <hour> <seconds> [stars]
#include "folk_draw.h"
#include "city_police_town.h"
#include "../src/game/CityPolice.h"
#include "../src/game/CityPoliceKit.h"
#include "../src/game/CityPoliceWorks.h"
#include <cstring>
#include <memory>
using namespace pm;

namespace {
struct Models { FolkMesh mesh[2]; PoliceThings things; PoliceStable stable; PoliceHangar hangar; NyEventThings events; FolkProps props; };
Models* g_m = nullptr;
const Vec3 kCloth[12] = { { .30f, .30f, .32f }, { .40f, .20f, .16f }, { .18f, .28f, .20f }, { .04f, .16f, .12f }, { .42f, .38f, .30f }, { .36f, .27f, .15f }, { .20f, .18f, .28f }, { .030f, .045f, .10f }, { .34f, .34f, .20f }, { .25f, .14f, .20f }, { .14f, .14f, .16f }, { .28f, .30f, .34f } };

void all(NyPart& out, const NyMover& m) { for (const NyModel& q : m.models) for (const Mat4& a : q.at) FolkMesh::append(out, q.part, a); }
void figure(NyPart& out, const PoliceFigure& f, double seconds) {
    static FolkPose pose;
    std::vector<EventPiece> held;
    std::vector<PolicePieceAt> things;
    policePose(f, seconds, pose, held, things);
    const Mat4 place = folkPlace(f.body.pos, f.body.yaw);
    g_m->mesh[f.woman & 1].draw(out, pose, place, kCloth[f.outfit % 12]);
    g_m->mesh[0].things(out, pose, place, g_m->props);
    for (const EventPiece& e : held) FolkMesh::append(out, g_m->events.models[(size_t)e.what].part, e.at * place);
    for (const PolicePieceAt& t : things) FolkMesh::append(out, g_m->things.models[(size_t)t.what].part, t.at * place);
}
PoliceFigure somebody(PoliceWear w, PoliceDo d, float x, float z, uint32_t seed, uint8_t outfit) {
    PoliceFigure f;
    f.wear = w; f.does = d; f.outfit = outfit; f.woman = seed & 1u;
    f.body.pos = Vec3(x, 0, z); f.body.yaw = PI; f.body.seed = seed * 7919u + 13u; f.body.hold = Vec3(.2f, 1.4f, 3.0f);
    return f;
}
void floorOf(NyPart& p) { nymesh::quad(p.of(NySkin::Stone), Vec3(-40, 0, -40), Vec3(-40, 0, 40), Vec3(40, 0, 40), Vec3(40, 0, -40), Vec3(.42f, .41f, .39f)); }

void sheet() {
    const struct { PoliceWear w; PoliceDo d; uint8_t o; } row[3][8] = {
        { { PoliceWear::Officer, PoliceDo::Belt, 7 }, { PoliceWear::OfficerVest, PoliceDo::Radio, 7 }, { PoliceWear::Sergeant, PoliceDo::Salute, 7 }, { PoliceWear::Warden, PoliceDo::Pad, 11 }, { PoliceWear::Tow, PoliceDo::Point, 10 }, { PoliceWear::Medic, PoliceDo::Carry, 3 }, { PoliceWear::Fireman, PoliceDo::Wrench, 5 }, { PoliceWear::FireChief, PoliceDo::Halt, 5 } },
        { { PoliceWear::Officer, PoliceDo::Halt, 7 }, { PoliceWear::Officer, PoliceDo::Torch, 7 }, { PoliceWear::OfficerVest, PoliceDo::Stunner, 7 }, { PoliceWear::Officer, PoliceDo::Lead, 7 }, { PoliceWear::Plain, PoliceDo::Cuffed, 2 }, { PoliceWear::Plain, PoliceDo::HandsUp, 1 }, { PoliceWear::Officer, PoliceDo::Knock, 7 }, { PoliceWear::Officer, PoliceDo::Comfort, 7 } },
        { { PoliceWear::Medic, PoliceDo::Kneel, 3 }, { PoliceWear::Plain, PoliceDo::Lie, 6 }, { PoliceWear::Medic, PoliceDo::Press, 3 }, { PoliceWear::Plain, PoliceDo::LieSide, 4 }, { PoliceWear::Plain, PoliceDo::SitGround, 8 }, { PoliceWear::Medic, PoliceDo::Litter, 3 }, { PoliceWear::Officer, PoliceDo::Pull, 7 }, { PoliceWear::Fireman, PoliceDo::Nothing, 5 } } };
    { std::vector<NyPart> parts(1); floorOf(parts[0]); PoliceFigure f = somebody(PoliceWear::Plain, PoliceDo::LieSide, 0, 0, 4, 4); figure(parts[0], f, 12.3); nyPicture(parts, Vec3(-1.6f, 1.6f, -1.8f), Vec3(0, .1f, 0), 50.0f, "build_ny/police/side.bmp"); }
    for (int r = 0; r < 3; ++r) for (int side = 0; side < 2; ++side) {
        std::vector<NyPart> parts(1);
        floorOf(parts[0]);
        for (int i = 0; i < 8; ++i) { PoliceFigure f = somebody(row[r][i].w, row[r][i].d, -4.2f + 1.2f * (float)i, 0, (uint32_t)(r * 8 + i + 1), row[r][i].o); if (r == 0 && i == 0) f.vest = true; figure(parts[0], f, 12.3); }
        char name[64]; std::snprintf(name, 64, "build_ny/police/sheet%d%c.bmp", r, side ? 'b' : 'a');
        nyPicture(parts, Vec3(side ? 1.8f : -1.2f, r == 2 ? 2.8f : 1.6f, side ? 6.8f : -6.8f), Vec3(0, r == 2 ? .5f : .95f, 0), 46.0f, name);
    }
}
void beasts() {
    std::vector<NyPart> parts(1);
    floorOf(parts[0]);
    for (int i = 0; i < 4; ++i) {
        PoliceMount h; h.pos = Vec3(-4.5f + 3.0f * (float)i, 0, 0); h.yaw = -2.2f; h.coat = (uint8_t)(i % 3); h.seed = 5u + (uint32_t)i; h.speed = i == 0 ? 0.0f : i < 3 ? 1.5f : 3.4f; h.travel = .45f * (float)i;
        g_m->stable.add(h, 8.0);
        PoliceFigure f = somebody(PoliceWear::Rider, i == 1 ? PoliceDo::Radio : i == 2 ? PoliceDo::Point : PoliceDo::Mounted, h.pos.x, 0, (uint32_t)i + 3u, 7); f.mounted = true; f.body.yaw = h.yaw; f.body.speed = h.speed; f.body.travel = h.travel;
        figure(parts[0], f, 8.0);
    }
    all(parts[0], g_m->stable);
    nyPicture(parts, Vec3(-1.0f, 1.9f, -8.5f), Vec3(0, 1.3f, 0), 58.0f, "build_ny/police/horses.bmp");
    PoliceCopter c; c.pos = Vec3(0, 6, 0); c.yaw = 2.3f; c.pitch = .1f; c.roll = .12f; c.spin = .5f; c.light = true;
    g_m->hangar.show(&c, 0.0);
    std::vector<NyPart> sky(1);
    all(sky[0], g_m->hangar);
    nyPicture(sky, Vec3(2, 3.5f, -13.0f), Vec3(0, 6.8f, 0), 52.0f, "build_ny/police/copter.bmp");
}
void shoot(PoliceTown& t, CityPolice& police, double seconds, const Vec3& mid, float back, const char* name, const Vec3* player = nullptr) {
    const std::vector<PoliceFigure>& who = police.figures();
    std::vector<NyPart> parts;
    t.around(parts, mid, 110.0f);
    parts.emplace_back();
    NyPart& extra = parts.back();
    if (player) { PoliceFigure me = somebody(PoliceWear::Plain, police.holding() ? PoliceDo::Cuffed : PoliceDo::HandsUp, player->x, player->z, 6, 1); me.body.pos = *player; figure(extra, me, seconds); }
    for (const PoliceFigure& p : who) figure(extra, p, seconds);
    for (const PoliceMount& h : police.mounts()) g_m->stable.add(h, seconds);
    for (const PolicePieceAt& p : police.pieces()) g_m->things.add(p.what, p.at);
    all(extra, g_m->stable); all(extra, g_m->things);
    g_m->events.show(police.scene().things); all(extra, g_m->events);
    for (const EventWagon& w : police.scene().wagons) { const WagonModel m = makeWagon(w.kind, w.look); for (const WagonPiece& q : m.pieces) { std::vector<Mat4> a; poseWagon(q, w.state, a); for (const Mat4& x : a) FolkMesh::append(extra, q.part, x); } }
    g_m->hangar.show(police.copter(), seconds); all(extra, g_m->hangar);
    // Of eight sides the one with the most room before it.
    float best = -1.0f; Vec3 eye = mid;
    for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16; const Vec3 d(std::sin(a), .16f, std::cos(a)); float hit = back; while (hit > 1.5f && t.ground.shown(mid + Vec3(0, 1.2f, 0) + d * hit, mid) <= 0.0f) hit -= .5f; if (hit > best) { best = hit; eye = mid + Vec3(0, 1.2f, 0) + d * hit; } }
    nyPicture(parts, eye, mid + Vec3(0, 1.0f, 0), 58.0f, name);
}
// After him: on foot, or in a car up an avenue, until they have him, shut the road or are over him.
void after(int argc, char** argv) {
    if (argc < 5) return;
    static PoliceTown t;
    t.build();
    const std::string what = argv[2];
    CityPolice police;
    const uint32_t seed = (uint32_t)std::atoi(argv[3]);
    police.init(t.city, t.net, t.tops, &t.d, t.walk, seed);
    police.tuning.town = false;
    const bool drives = what != "arrest";
    PoliceFeed f; f.hour = (float)std::atof(argv[4]); f.cash = 1000; f.coat = 1;
    f.player = drives ? Vec3(-327.0f, 0, -850.0f) : Vec3(-55.0f, 0, -180.0f);
    if (!drives) t.ground.settle(f.player, .34f, 8.0f);
    f.driving = drives; f.carSpeed = drives ? 16.0f : 0.0f; f.carPaint = 3; f.carPlate = 77;
    float dir = 1.0f, since = 0.0f;
    Vec3 mid;
    for (int i = 0; i < 30 * 100; ++i) {
        if (drives) { f.playerVel = Vec3(0, 0, dir * 16.0f); f.player.z += dir * 16.0f / 30.0f; if (f.player.z > 380.0f) dir = -1.0f; if (f.player.z < -900.0f) dir = 1.0f; }
        f.look = Vec3(0, -.1f, dir); f.eye = f.player + Vec3(0, 2.2f, -dir * 6.0f); f.seconds += 1.0 / 30.0;
        if (i == 30 || i % 240 == 239) police.works().known({ what == "arrest" ? PoliceAct::Assault : PoliceAct::Blast, 1.0f, f.player, f.playerVel, PoliceLook(), i == 30, 0.0f, 1 });
        police.update(f, 1.0f / 30.0f);
        PoliceOrder o; while (police.take(o)) if (o.kind == PoliceOrder::Move) { i = 99999; break; }
        PoliceRide ride; while (police.takeRide(ride)) {}
        bool now = false;
        if (what == "block") for (const EventWagon& w : police.scene().wagons) { mid = w.state.pos; now = true; break; }
        if (what == "copter") if (const PoliceCopter* c = police.copter()) if (lengthXZ(c->pos - f.player) < 60.0f) { now = true; mid = c->pos; }
        if (what == "arrest") { now = police.stance() == PoliceStance::Cuffs || (police.stance() == PoliceStance::Hunt && !police.figures().empty() && lengthXZ(police.figures()[0].body.pos - f.player) < 7.0f); mid = f.player; }
        if (now && (since += 1.0f / 30.0f) > (argc > 6 ? (float)std::atof(argv[6]) : 1.0f)) break;
    }
    std::printf("after %.0f s: stance %d, %zu people, %zu wagons, %zu things, %zu lights at %.1f %.1f %.1f\n", f.seconds, (int)police.stance(), police.figures().size(), police.scene().wagons.size(), police.scene().things.size(), police.scene().lights.size(), mid.x, mid.y, mid.z);
    for (const PoliceFigure& p : police.figures()) std::printf("  wear %d does %d at %.1f %.2f %.1f\n", (int)p.wear, (int)p.does, p.body.pos.x, p.body.pos.y, p.body.pos.z);
    // The player himself, for the picture only.
    char name[96]; std::snprintf(name, 96, "build_ny/police/a_%s%u.bmp", argv[2], seed);
    shoot(t, police, f.seconds, mid, argc > 5 ? (float)std::atof(argv[5]) : 8.0f, name, drives ? nullptr : &f.player);
}
// A moment of the town, looked at from beside whoever the scene is about.
void town(int argc, char** argv) {
    if (argc < 6) return;
    static PoliceTown t;
    t.build();
    CityPolice names, police;
    int kind = -1;
    for (int i = 0; i < names.sceneKinds(); ++i) if (!std::strcmp(names.sceneName(i), argv[2])) kind = i;
    const uint32_t seed = (uint32_t)std::atoi(argv[3]);
    const float hour = (float)std::atof(argv[4]), secs = (float)std::atof(argv[5]);
    const int level = argc > 6 ? std::atoi(argv[6]) : 0;
    uint32_t r = seed * 2654435761u | 1u;
    Vec3 at(-280.0f + 40.0f * (float)seed, 0, 402.0f);
    if (std::strcmp(argv[2], "riders")) while (!t.walk.randomSpot(Vec3(-60.0f, 0, -300.0f + 90.0f * (float)(seed % 7)), 5.0f, 90.0f, r, at) || !t.ground.settle(at, .34f, 1.0f)) {}
    police.init(t.city, t.net, t.tops, &t.d, t.walk, seed * 31u + 5u);
    police.tuning.town = false;
    PoliceFeed f; f.hour = hour; f.cash = 1000; f.coat = 1; f.player = at; f.eye = at + Vec3(0, 1.8f, 0);
    police.update(f, 1.0f / 30.0f);
    if (kind >= 0 && !police.begin(kind, at)) { std::printf("no place for it\n"); return; }
    if (level) police.works().known({ level > 3 ? PoliceAct::Blast : PoliceAct::Assault, 1.0f, at, Vec3(), PoliceLook(), true, 0.0f, 1 });
    if (kind >= 0) f.player = at + Vec3(0, 0, 30.0f);
    if (!std::strcmp(argv[2], "riders")) f.player = Vec3(-195.0f, 0, 560.0f);
    for (int i = 0; i < (int)(secs * 30.0f); ++i) {
        f.seconds += 1.0 / 30.0; f.eye = f.player + Vec3(0, 1.8f, 0);
        police.update(f, 1.0f / 30.0f);
        PoliceOrder o; while (police.take(o)) if (o.kind == PoliceOrder::Move) f.player = o.pos;
        PoliceRide ride; while (police.takeRide(ride)) {}
    }
    const std::vector<PoliceFigure>& who = police.figures();
    Vec3 mid = f.player;
    if (kind >= 0 && !who.empty()) { mid = Vec3(); for (const PoliceFigure& p : who) mid = mid + p.body.pos * (1.0f / (float)who.size()); }
    std::printf("%zu people, %zu mounts, %zu pieces, %zu things, %zu wagons, stars %d, at %.1f %.1f %.1f\n", who.size(), police.mounts().size(), police.pieces().size(), police.scene().things.size(), police.scene().wagons.size(), police.stars(), mid.x, mid.y, mid.z);
    for (const PoliceFigure& p : who) std::printf("  wear %d does %d pose %d act %d at %.1f %.2f %.1f yaw %.2f speed %.1f\n", (int)p.wear, (int)p.does, (int)p.body.pose, (int)p.body.act, p.body.pos.x, p.body.pos.y, p.body.pos.z, p.body.yaw, p.body.speed);
    for (const PoliceSpeech& l : police.lines()) std::printf("  %s: %s\n", l.who.c_str(), l.text.c_str());
    const float back = argc > 7 ? (float)std::atof(argv[7]) : 5.5f;
    char name[96]; std::snprintf(name, 96, "build_ny/police/t_%s%u_%s.bmp", argv[2], seed, argv[5]);
    shoot(t, police, f.seconds, mid, back, name);
}
// Joints where joints can be, feet and backs not under the ground, for everything they do.
void duty() {
    int bad = 0, low = 0, far_ = 0, n = 0;
    const HumanRig& r = folkRig();
    for (int d = 0; d < (int)PoliceDo::Count; ++d) for (int w = 0; w < 24; ++w) {
        PoliceFigure f = somebody((PoliceWear)(w % (int)PoliceWear::Count), (PoliceDo)d, 0, 0, (uint32_t)(d * 31 + w), 7);
        f.body.scale = .92f + .006f * (float)w; f.body.hold = Vec3(-1.5f + .13f * (float)w, .3f + .07f * (float)w, 1.5f + .1f * (float)w);
        if (d == (int)PoliceDo::Mounted) f.mounted = true;
        FolkPose p; std::vector<EventPiece> held; std::vector<PolicePieceAt> things;
        int here = 0;
        for (int k = 0; k < 20; ++k) {
            policePose(f, 3.0 + .37 * k, p, held, things);
            ++n;
            for (size_t b = 0; b < p.pose.worldPos.size() && b < (size_t)r.skel.count(); ++b) {
                const Vec3 at = p.pose.worldPos[b];
                if (!std::isfinite(at.x + at.y + at.z)) ++bad;
                if (at.y < -.02f) { ++low; ++here; if (here == 1) std::printf("    %s at %.3f\n", r.skel.bones[b].name.c_str(), at.y); }
                const int up = r.skel.bones[b].parent;
                if (up >= 0) { const float want = length(r.skel.bones[b].bindLocalPos), got = length(at - p.pose.worldPos[(size_t)up]); if (r.skel.bones[b].isDeform() && (int)b != r.pelvis && std::fabs(got - want) > .012f + .06f * want) { if (++far_ < 6) std::printf("    %s from %s: %.3f, made %.3f\n", r.skel.bones[b].name.c_str(), r.skel.bones[(size_t)up].name.c_str(), got, want); } }
            }
        }
        if (here) std::printf("    under the ground: does %d, scale %.2f\n", d, f.body.scale);
    }
    check(bad == 0, "no joint is nowhere", bad);
    check(low == 0, "and none is under the ground", low);
    check(far_ == 0, "bones keep their length", far_);
    // Thirty of them in the picture, posed and dressed.
    PoliceFigure one = somebody(PoliceWear::OfficerVest, PoliceDo::Radio, 0, 0, 5, 7); one.body.pose = EventPose::Walk; one.body.speed = 1.3f;
    FolkPose p; std::vector<EventPiece> held; std::vector<PolicePieceAt> things; std::vector<Mat4> bones(64);
    const double t0 = nowMs();
    for (int i = 0; i < 30000; ++i) { one.body.travel = .013f * (float)i; policePose(one, .01 * i, p, held, things); folkBones(p, g_m->mesh[0].rig, Mat4::identity(), bones.data()); }
    const double ms = (nowMs() - t0) / 1000.0;
    check(ms < .2, "thirty posed and dressed, ms a frame", ms);
    size_t tris = 0, most = 0;
    for (const NyModel& m : g_m->things.models) { tris += m.part.tris(); most = std::max(most, m.part.tris()); check(m.part.tris() > 0, "a piece has a shape", (double)m.part.tris()); }
    size_t horse = 0, copter = 0;
    for (int i = 0; i < PoliceStable::kPieces; ++i) horse += g_m->stable.models[(size_t)i].part.tris();
    for (const NyModel& m : g_m->hangar.models) copter += m.part.tris();
    std::printf("  %d poses; triangles: %zu in all pieces, the greatest %zu, a horse %zu, the helicopter %zu\n", n, tris, most, horse, copter);
}
}

int main(int argc, char** argv) {
    const char* what = argc > 1 ? argv[1] : "duty";
    auto m = std::make_unique<Models>(); g_m = m.get();
    if (!m->mesh[0].load("assets/character/ped_man/resident.mesh") || !m->mesh[1].load("assets/character/ped_woman/resident.mesh")) { std::printf("no meshes\n"); return 1; }
    if (!std::strcmp(what, "sheet")) { sheet(); return 0; }
    if (!std::strcmp(what, "beasts")) { beasts(); return 0; }
    if (!std::strcmp(what, "duty")) { duty(); return verdict(); }
    if (!std::strcmp(what, "after")) after(argc, argv);
    if (!std::strcmp(what, "town")) town(argc, argv);
    return 0;
}
