// The police, the medics and whoever rides: real people by name (TownsfolkCast.cpp, services), never met by
// chance, and on their saddles the way the models are built (WagonRiders).
//   tools/street/services.bat
#include "../src/game/CityPoliceDraw.h"
#include "../src/game/FolkBody.h"
#include "../src/game/Townsfolk.h"
#include "../src/game/WagonRiders.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, double got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-72s %.4f\n", ok ? "ok  " : "FAIL", what, got); }

int main() {
    Townsfolk town;
    town.build(folkRig());
    const auto& cast = town.members();
    int first = (int)cast.size();
    for (int i = 0; i < (int)cast.size(); ++i) if (!(cast[(size_t)i].share > 0.0f)) { first = i; break; }
    int after = 0;
    for (int i = first; i < (int)cast.size(); ++i) after += cast[(size_t)i].share > 0.0f || cast[(size_t)i].places != 0;
    std::printf("%d of the cast, %d of the services\n", (int)cast.size(), (int)cast.size() - first);
    check(first < (int)cast.size() && after == 0, "the services are the last of the list", after);

    // ---- nobody meets them: every place, every hour, men, women, anybody, sitting or standing
    long asked = 0, met = 0;
    for (int place = 0; place < (int)TownsfolkPlace::Count; ++place) for (int h = 0; h < 48; ++h) for (int sex = -1; sex < 2; ++sex) for (int act = 0; act < 2; ++act) for (uint32_t s = 0; s < 40; ++s) {
        TownsfolkMoment m; m.place = (TownsfolkPlace)place; m.hour = .5f * (float)h; m.sex = sex; m.act = act ? FolkAct::Strap : FolkAct::Stand;
        ++asked;
        const int look = town.lookFor(s * 2654435761u + (uint32_t)(h * 977 + place), m);
        if (town.models()[(size_t)town.modelOf(look)].member >= first) { if (met++ < 8) std::printf("   place %d at %.1f sex %d: %s\n", place, m.hour, sex, town.memberOf(look).name); }
    }
    check(met == 0, "nobody of them is met by chance", (double)met);

    // ---- everybody asked for by name is there, of the right sex, without a bag
    int wrong = 0;
    std::set<int> faces;
    for (int w = 1; w < (int)PoliceWear::Count; ++w) for (int woman = 0; woman < 2; ++woman) for (uint32_t s = 0; s < 60; ++s) {
        const char* name = CityPoliceDraw::memberOf((PoliceWear)w, woman != 0, s * 7919u);
        if (!name) { ++wrong; continue; }
        const int look = town.named(name, s * 7919u);
        const auto& m = town.memberOf(look);
        if (std::strcmp(m.name, name) || town.bagged(look) || (w != (int)PoliceWear::Tow && (m.who.fig.female > .5f) != (woman != 0))) { ++wrong; std::printf("   %s\n", name); }
        if (w == 1) faces.insert(look);
    }
    check(wrong == 0, "police, medics, firemen are who they should be", wrong);
    check(faces.size() > 60, "officers of so many faces", (double)faces.size());

    // ---- on wheels: hips, hands and feet where the model has them
    FolkPose pose;
    float hips = 0, hands = 0, feet = 0, head = 0, bad = 0;
    int riders = 0;
    for (int k = 0; k < kWagonKinds; ++k) for (int look = 0; look < wagon::kLooks; ++look) {
        const WagonModel model = makeWagon((WagonKind)k, look);
        for (const WagonPiece& p : model.pieces) {
            if (p.stick != WagonStick::Body) continue;
            ++riders;
            float mh = 0, mf = 0, mp = 0, mk = 0;
            for (int t = 0; t < 24; ++t) {
                WagonState s; s.turn = .3f * (float)t; s.steer = .25f * std::sin((float)t); s.work = p.absent ? 0.0f : 1.0f;
                const float scale = .94f + .004f * (float)t;
                const Mat4 skull = WagonRiders::pose({ *p.who, s, (WagonKind)k, look, 77u + (uint32_t)t, 5.0f }, scale, 100.0 + t, pose);
                const HumanRig& r = folkRig();
                mp = std::max(mp, length(lerp(pose.joint(r.thigh[0]), pose.joint(r.thigh[1]), .5f) - p.who->hip));
                mk = std::max(mk, length(transformPoint(skull, Vec3()) - p.who->head));
                for (int i = 0; i < 2; ++i) {
                    Vec3 h = p.who->hand[i], f = p.who->foot[i];
                    if (p.who->steers) h = Vec3(0, 0, p.who->forkZ) + rotate(Quat::rotY(s.steer), h - Vec3(0, 0, p.who->forkZ));
                    if (p.who->pedals) { const float a = (i ? 0.0f : PI) - s.turn; f = Vec3((i ? 1.f : -1.f) * p.who->apart, p.who->crank.y + p.who->rise * std::sin(a), p.who->crank.z + p.who->reach * std::cos(a)); }
                    if (p.who->steers || (p.who->stands && k == (int)WagonKind::Refuse)) { const Vec3 e = folkPalm(pose, i) - h; if (std::getenv("HANDS") && look == 0 && t < 5) std::printf("      %d steer %.2f hand %d at %.2f %.2f %.2f off %.3f %.3f %.3f, shoulder %.2f %.2f %.2f reach %.3f\n", k, s.steer, i, h.x, h.y, h.z, e.x, e.y, e.z, pose.joint(r.upperarm[i]).x, pose.joint(r.upperarm[i]).y, pose.joint(r.upperarm[i]).z, (r.upperArmLen + r.forearmLen) * scale); mh = std::max(mh, length(e)); }
                    if (!p.who->stands) mf = std::max(mf, length(pose.joint(r.foot[i]) - f) - (p.who->pedals ? .10f : 0.0f));      // a heel may come up
                }
                for (int b = 0; b < kHumanSkinBoneCount; ++b) { const Vec3& v = pose.pose.worldPos[(size_t)b]; if (!(std::fabs(v.x) + std::fabs(v.y) + std::fabs(v.z) < 9.0f)) ++bad; }
            }
            if (look == 0) std::printf("   %-12s part %d: hips off %.3f, hands %.3f, feet %.3f, skull %.3f\n", wagonSize((WagonKind)k).name, p.who->part, mp, mh, mf, mk);
            hips = std::max(hips, mp); hands = std::max(hands, mh); feet = std::max(feet, mf); head = std::max(head, mk);
        }
    }
    check(riders >= 20, "figures on the models", riders);
    check(bad == 0, "every joint is somewhere", bad);
    check(hips < .02f, "hips on the saddle, m", hips);
    check(hands < .09f, "hands on the bars wherever they are turned, m", hands);
    check(feet < .06f, "feet on the pedals wherever they are, m", feet);
    check(head < .25f, "the head about where the figure has it, bars hard over, m", head);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
