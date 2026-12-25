// minds_view.cpp - the street with its people as Folk shows them once it follows Minds,
// seen by a passer-by. Needs the two additions to Folk (PM_FOLK_FOLLOWS).
//   bash build_ny/minds/b.sh minds_view [view, -1 for all] [seconds]      build_ny/minds/view_N.bmp
// From the eighth view on the street is run until somebody does this or that, and the eye steps up to them.
#include "../src/game/Folk.h"
#ifndef PM_FOLK_FOLLOWS
#include <cstdio>
int main() { std::printf("minds_view: Folk does not follow Minds here\n"); return 0; }
#else
#include "minds_run.h"
#include "minds_draw.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace pm;

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const int only = argc > 1 ? std::atoi(argv[1]) : -1;
    const float secs = argc > 2 ? (float)std::atof(argv[2]) : 25.0f;
    static MindsRun r;
    r.build();
    static HumanRig rig; rig.build();
    static Townsfolk town; town.build(rig);
    static Folk f;
    f.survey(r.city, r.detail, r.tops);
    f.town = &town;
    f.init(rig);
    static FolkProps props;
    static MindsStage stage;
    stage.init(&r.minds, &r.tops);
    const std::unique_ptr<NyMover> things = stage.makeThings();
    f.stage = &stage;
    static NyAnimals beasts;
    // The eye, and what it looks at.
    struct View { const char* name; Vec3 eye, at; float hour, rain; const char* doing = nullptr; } views[] = {
        { "Fifth and 18th, going to work", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 8.5f, 0 },
        { "a crossing at noon", Vec3(-47, 2.2f, -238), Vec3(-62, 0.6f, -224), 12.6f, 0 },
        { "by the park gate", Vec3(-70, 2.0f, 548), Vec3(-46, 0.9f, 566), 15.3f, 0 },
        { "Orchard Row in the evening", Vec3(443, 1.8f, -345), Vec3(443, 1.2f, -315), 19.6f, 0 },
        { "Kings, the stoops, school", Vec3(2540, 2.1f, 186), Vec3(2524, 1.0f, 204), 8.0f, 0 },
        { "downtown in the rain", Vec3(-47, 1.8f, -62), Vec3(-47, 1.2f, -30), 17.6f, 0.7f },
        { "Kings, the shops", Vec3(2372, 1.9f, -112), Vec3(2386, 1.0f, -90), 12.4f, 0 },
        { "Harlan Terminal", Vec3(60, 2.2f, 78), Vec3(76, 1.0f, 98), 17.7f, 0 },
        { "a pram on a stoop", Vec3(2280, 1.7f, 445), Vec3(2290, 1.0f, 445), 15.6f, 0, "lift" },
        { "well met", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 12.5f, 0, "greets" },
        { "a line at a stall", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 12.7f, 0, "queue" },
        { "on a bench", Vec3(-70, 2.0f, 548), Vec3(-46, 0.9f, 566), 13.3f, 0, "sit" },
        { "down to the trains", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 17.6f, 0, "stairs" },
        { "a dog and its owner", Vec3(2445, 1.7f, 325), Vec3(2455, 1.3f, 325), 7.3f, 0, "dog" },
        { "at the stop", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 8.6f, 0, "waits for the bus" },
        { "which way, please", Vec3(-47, 1.7f, -262), Vec3(-47, 1.3f, -230), 14.5f, 0, "tells the way" } };
    int i = 0;
    for (View& v : views) {
        const int n = i++;
        if (only >= 0 && n != only) continue;
        r.turn = 0.0f;
        Vec3 d = v.at - v.eye;
        r.yaw = std::atan2(d.x, d.z);
        r.f.day = 1;
        r.go(v.eye, v.hour, v.rain);
        double cost = 0, worst = 0; int frames = 0;
        for (int k = 0; k < (int)((v.doing ? 260.0f : secs) * 60.0f); ++k) {
            r.step(1.0f / 60.0f);
            // There is one: up to them, and a second more for the picture to be made.
            if (v.doing && k > 240) {
                const MindPerson* best = nullptr;
                for (const auto& p : r.minds.people()) {
                    if (p->hidden || !p->seen || p->boss || p->away > 110.0f || p->since < 1.0f) continue;
                    const bool is = !std::strcmp(v.doing, "lift") ? p->gesture == MindGesture::Lift : !std::strcmp(v.doing, "sit") ? folkSits(p->act) && p->posed : !std::strcmp(v.doing, "dog") ? p->dog && p->speed > 0.8f : !std::strcmp(p->doing, v.doing);
                    if (!is || (!std::strcmp(v.doing, "greets") && !(p->gesture == MindGesture::Shake || p->gesture == MindGesture::Hug))) continue;
                    if (!best || p->away < best->away) best = p.get();
                }
                if (best) {
                    const float a = best->yaw + (std::strcmp(v.doing, "dog") ? 1.25f : 0.7f);
                    v.at = best->pos + Vec3(0, 0.95f, 0);
                    for (float e : { 0.0f, 2.4f, -1.2f, 1.2f, 3.1f }) { v.eye = best->pos + Vec3(std::sin(a + e), 0, std::cos(a + e)) * 4.2f + Vec3(0, 1.75f, 0); if (r.minds.net().freeLine(Vec3(v.eye.x, 0, v.eye.z), Vec3(v.eye.x, 0, v.eye.z) + (v.at - v.eye) * 0.6f, 0.2f)) break; }
                    std::printf("  at %.1f s: %s, act %d, seat %.2f, at %.1f %.2f %.1f, %.0f m off\n", (double)k / 60.0, best->doing, (int)best->act, best->fit.seat, best->pos.x, best->pos.y, best->pos.z, best->away);
                    if (best->pos.y < -0.5f) v.eye.y = std::min(v.eye.y, -0.55f);        // under the slab, where the walls are seen through from behind
                    d = v.at - v.eye;                                    // Minds is not told: a leap of the eye is a new street
                    k = 1 << 28;
                }
            }
            FolkFeed e;
            e.eye = v.eye; e.fwd = normalize(d); e.player = r.f.player; e.afoot = false; e.hour = r.f.hour; e.seconds = r.f.seconds; e.rain = v.rain; e.degrees = 12.0f;
            const double t0 = now();
            f.update(e, 1.0f / 60.0f);
            const double t = now() - t0;
            if (k > 60) { cost += t; worst = std::max(worst, t); ++frames; }
        }
        std::printf("%d %s: %zu minds, %d shown, %zu dogs; bodies %.3f ms a frame, worst %.2f\n", n, v.name, r.minds.bodies().size(), f.count(), stage.dogs().size(), 1e3 * cost / std::max(frames, 1), 1e3 * worst);
        std::vector<NyPart> parts;
        for (const NyPart& p : r.detail.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            if (p.empty()) continue;
            p.bounds(lo, hi);
            if (lo.x > v.eye.x + 80 || hi.x < v.eye.x - 80 || lo.z > v.eye.z + 80 || hi.z < v.eye.z - 80) continue;
            parts.push_back(p);
        }
        parts.emplace_back();
        NyPart& g = parts.back();
        // The road, and the pavements a finger higher.
        nymesh::box(g.of(NySkin::Pavement), Vec3(v.eye.x, -0.09f, v.eye.z), Vec3(90, 0.05f, 90), Vec3(.13f, .13f, .14f));
        for (const std::vector<NyBlock>* list : { &r.city.blocks(), &r.city.kings() }) for (const NyBlock& b : *list) {
            const Vec3 mid(0.5f * (b.px0 + b.px1), -0.04f, 0.5f * (b.pz0 + b.pz1)), half(0.5f * (b.px1 - b.px0), 0.04f, 0.5f * (b.pz1 - b.pz0));
            if (std::fabs(mid.x - v.eye.x) < half.x + 90 && std::fabs(mid.z - v.eye.z) < half.z + 90) nymesh::box(g.of(NySkin::Pavement), mid, half, Vec3(.40f, .40f, .38f));
        }
        for (const MindStrip& s : r.minds.net().strips()) if (s.kind == MindGround::Crossing && lengthXZ(s.from - v.eye) < 60)
            for (float a = s.road0 + 0.3f; a < s.road1; a += 1.1f) { const Vec3 c = s.at(a, 0.0f); nymesh::box(g.of(NySkin::Pavement), Vec3(c.x, -0.035f, c.z), Vec3(std::fabs(s.dir.x) * 0.28f + std::fabs(s.right.x) * 1.5f, 0.005f, std::fabs(s.dir.z) * 0.28f + std::fabs(s.right.z) * 1.5f), Vec3(.62f, .62f, .6f)); }
        for (const MindCar& c : r.cars) {
            const Mat4 at = matFromQuatPos(Quat::rotY(std::atan2(c.fwd.x, c.fwd.z)), c.pos);
            NyPart car;
            const bool big = c.halfLength > 3.2f;
            const Vec3 col = big ? Vec3(.55f, .56f, .6f) : length(c.vel) > 0.5f ? Vec3(.60f, .45f, .05f) : Vec3(.30f, .32f, .36f);
            nymesh::box(car.of(NySkin::Metal), Vec3(0, big ? 1.5f : 0.58f, 0), Vec3(c.halfWidth, big ? 1.25f : 0.33f, c.halfLength), col);
            if (!big) nymesh::box(car.of(NySkin::Metal), Vec3(0, 1.15f, -0.2f), Vec3(c.halfWidth * 0.82f, 0.26f, c.halfLength * 0.52f), Vec3(.10f, .12f, .14f));
            FolkMesh::append(g, car, at);
        }
        for (const auto& p : f.people()) {
            const float away = length(p->pos - v.eye);
            if (away > 75.0f || p->town < 0 || p->bones.empty()) continue;
            mindsBody(g, town, p->town, away < 14.0f ? 0 : away < 34.0f ? 1 : 2, p->bones.data());
            if (away < 30.0f) for (int k = 0; k < p->pose.items; ++k) FolkMesh::append(g, props.models[(size_t)p->pose.item[k].prop].part, matFromQuatPos(p->pose.item[k].rot, p->pose.item[k].pos) * p->place);
        }
        mindsMover(g, *things, v.eye, 60.0f);
        beasts.clear();
        for (const AnimalPose& a : stage.dogs()) beasts.add(a);
        mindsMover(g, beasts, v.eye, 60.0f);
        char file[64];
        std::snprintf(file, sizeof(file), "build_ny/minds/view_%d.bmp", n);
        nyPicture(parts, v.eye, v.at, 58.0f, file);
    }
    return 0;
}
#endif
