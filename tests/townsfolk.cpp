// townsfolk.cpp - are the townsfolk whole, dressed, different, cheap, and dressed for the day.
//   bash build_ny/people/go.sh townsfolk            "pieces" as an argument lists what the triangles go into
#include "../src/game/FolkGait.h"
#include "../src/game/Townsfolk.h"
#include "../src/world/NewYork.h"
#include "folk_fit.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
using namespace pm;
using tfolk::TfMesh; using tfolk::TfPiece;

namespace {
int g_checks = 0, g_failed = 0;
void check(bool ok, const char* what, double got) { ++g_checks; if (!ok) ++g_failed; std::printf("%s  %s (%.4g)\n", ok ? "ok  " : "FAIL", what, got); }
double ms(std::chrono::steady_clock::time_point a) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); }

struct Tri { Vec3 p[3]; int part; uint32_t at; };
void trisOf(const TfMesh& m, const TfPiece& s, std::vector<Tri>& out) {
    out.clear();
    for (int k = 0; k < 2; ++k) for (uint32_t i = s.from[k]; i + 3 <= s.to[k]; i += 3) {
        Tri t; t.part = k; t.at = i;
        for (int j = 0; j < 3; ++j) t.p[j] = m.part[k].v[m.part[k].idx[i + (uint32_t)j]].pos;
        out.push_back(t);
    }
}

// How a closed piece fails to be one: edges that are not walked once each way.
int openEdges(const std::vector<Tri>& ts) {
    std::map<std::array<int, 3>, int> ids;
    std::map<std::pair<int, int>, int> edges;
    for (const Tri& t : ts) {
        int v[3];
        for (int j = 0; j < 3; ++j) { const std::array<int, 3> key{ (int)std::lround(t.p[j].x * 2e5f), (int)std::lround(t.p[j].y * 2e5f), (int)std::lround(t.p[j].z * 2e5f) }; v[j] = ids.emplace(key, (int)ids.size()).first->second; }
        if (v[0] == v[1] || v[1] == v[2] || v[0] == v[2]) continue;
        for (int j = 0; j < 3; ++j) { const int a = v[j], b = v[(j + 1) % 3]; edges[{ std::min(a, b), std::max(a, b) }] += a < b ? 1 : -1; }
    }
    int bad = 0;
    for (const auto& e : edges) bad += e.second != 0;
    return bad;
}

void skin(const TfMesh& m, const Mat4* b, std::vector<Vec3> (&out)[2]) {
    for (int k = 0; k < 2; ++k) {
        out[k].resize(m.part[k].v.size());
        for (size_t i = 0; i < out[k].size(); ++i) { const SkinVertex& s = m.part[k].v[i]; Vec3 p; for (int j = 0; j < 4; ++j) if (s.weight[j]) p += transformPoint(b[s.bone[j]], s.pos) * ((float)s.weight[j] / 255.0f); out[k][i] = p; }
    }
}

struct Flat : FolkFeet::Floor { float under(float, float, float) const override { return 0.0f; } };
void walking(float seconds, const FolkWho& who, FolkPose& out) {
    Flat flat; FolkFeet feet; feet.place(Vec3(), 0, who.scale, who.seed);
    Vec3 pos;
    for (int i = 0; i < (int)((2.0f + seconds) * 60.0f); ++i) { pos.z += 1.3f / 60.0f; feet.step(1.0f / 60.0f, pos, 0, Vec3(0, 0, 1.3f), flat); }
    FolkStride s; feet.stride(s);
    folkWalk(s, FolkCarry::Free, 3.0f, who, out);
}

// A point of the lower thing under a point of the upper one, as they lie when nobody moves.
struct Pair { int part; uint32_t v; int hp; uint32_t ht; float a, b, gap; const char* low; const char* high; };
bool ray(const Vec3& o, const Vec3& d, const Tri& t, float& far_, float& a, float& b) {
    const Vec3 e1 = t.p[1] - t.p[0], e2 = t.p[2] - t.p[0], p = cross(d, e2);
    const float det = dot(e1, p);
    if (std::fabs(det) < 1e-12f) return false;
    const Vec3 s = o - t.p[0], q = cross(s, e1);
    a = dot(s, p) / det; b = dot(d, q) / det; far_ = dot(e2, q) / det;
    return a >= 0 && b >= 0 && a + b <= 1 && far_ >= 0;
}
} // namespace

int main(int argc, char** argv) {
    const bool list = argc > 1 && !std::strcmp(argv[1], "pieces");
    const HumanRig& rig = folkRig();
    Townsfolk town;
    auto t0 = std::chrono::steady_clock::now();
    town.build(rig);
    const double cut = ms(t0);
    const auto& models = town.models();
    const auto& cast = town.members();
    std::printf("%d people, %d models, cut in %.0f ms\n", (int)cast.size(), (int)models.size(), cut);
    check(cast.size() >= 60, "sixty people or more were thought of", (double)cast.size());
    check(cut < 6000.0, "the wardrobe is cut in a few seconds at most, whatever else runs", cut);

    // ---- triangles, bytes --------------------------------------------------------------------
    {
        double sum[3] = {}, most[3] = {};
        size_t bytes[3] = {};
        std::map<std::string, double> into[3];
        for (const auto& m : models) for (int l = 0; l < 3; ++l) {
            const double n = m.mesh[l].triangles();
            sum[l] += n; most[l] = std::max(most[l], n);
            for (int k = 0; k < 2; ++k) bytes[l] += m.mesh[l].part[k].v.size() * sizeof(SkinVertex) + m.mesh[l].part[k].idx.size() * 4;
            for (const TfPiece& p : m.mesh[l].pieces) into[l][p.name] += (double)(p.to[0] - p.from[0] + p.to[1] - p.from[1]) / 3.0 / (double)models.size();
        }
        for (double& s : sum) s /= (double)models.size();
        std::printf("triangles near / mid / far: %.0f / %.0f / %.0f on average, %.0f / %.0f / %.0f at most; %.1f / %.1f / %.1f MB\n", sum[0], sum[1], sum[2], most[0], most[1], most[2], (double)bytes[0] / 1048576.0, (double)bytes[1] / 1048576.0, (double)bytes[2] / 1048576.0);
        if (list) for (int l = 0; l < 3; ++l) {
            std::vector<std::pair<double, std::string>> v;
            for (const auto& i : into[l]) v.push_back({ i.second, i.first });
            std::sort(v.rbegin(), v.rend());
            for (size_t i = 0; i < v.size() && i < 26; ++i) std::printf("%s %.0f, ", v[i].second.c_str(), v[i].first);
            std::printf("\n");
        }
        check(sum[0] < 5200 && most[0] < 6700, "near: about five thousand triangles", sum[0]);
        check(sum[1] < 1800 && most[1] < 2500, "middle: about seventeen hundred", sum[1]);
        check(sum[2] < 480 && most[2] < 700, "far: under five hundred", sum[2]);
        check((double)(bytes[1] + bytes[2]) / 1048576.0 < 45.0, "what is always on the card stays small, MB", (double)(bytes[1] + bytes[2]) / 1048576.0);
    }

    // ---- the meshes themselves ------------------------------------------------------------------
    {
        int badWeight = 0, badBone = 0, badNormal = 0, badColour = 0, badIndex = 0, inside = 0, open = 0, pieces = 0, closed = 0, tris = 0, against = 0, empty = 0, offBody = 0;
        std::map<std::string, int> openBy, insideBy, againstBy;
        std::vector<Tri> ts;
        for (const auto& m : models) for (int l = 0; l < 3; ++l) {
            const TfMesh& me = m.mesh[l];
            for (int k = 0; k < 2; ++k) {
                for (const SkinVertex& v : me.part[k].v) {
                    badWeight += v.weight[0] + v.weight[1] + v.weight[2] + v.weight[3] != 255;
                    for (int j = 0; j < 4; ++j) badBone += v.weight[j] && v.bone[j] >= kHumanSkinBoneCount;
                    badNormal += !(std::fabs(length(v.nrm) - 1.0f) < 0.02f);
                    badColour += !(v.col.x >= 0 && v.col.x <= 1.25f && v.col.y >= 0 && v.col.y <= 1.25f && v.col.z >= 0 && v.col.z <= 1.25f);
                    offBody += !(v.pos.y > -0.02f && v.pos.y < 2.25f && std::fabs(v.pos.x) < 0.75f && std::fabs(v.pos.z) < 0.75f);
                }
                for (uint32_t i : me.part[k].idx) badIndex += i >= me.part[k].v.size();
                for (size_t i = 0; i + 2 < me.part[k].idx.size(); i += 3) {
                    const SkinVertex &a = me.part[k].v[me.part[k].idx[i]], &b = me.part[k].v[me.part[k].idx[i + 1]], &c = me.part[k].v[me.part[k].idx[i + 2]];
                    const Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
                    if (length(n) < 1e-9f) { ++empty; continue; }
                    ++tris;
                    if (dot(normalize(n), a.nrm + b.nrm + c.nrm) < -0.3f) { ++against; for (const TfPiece& p : me.pieces) if (i >= p.from[k] && i < p.to[k]) ++againstBy[p.name]; }
                }
            }
            for (const TfPiece& p : me.pieces) {
                ++pieces;
                if (!p.closed) continue;
                ++closed;
                trisOf(me, p, ts);
                const int o = openEdges(ts);
                if (o) { ++open; ++openBy[p.name]; continue; }
                double vol = 0; for (const Tri& t : ts) vol += (double)dot(t.p[0], cross(t.p[1], t.p[2])) / 6.0;
                if (vol < -1e-9) { ++inside; ++insideBy[p.name]; }
            }
        }
        std::printf("%d pieces, %d of them closed, %d triangles\n", pieces, closed, tris);
        for (const auto& i : openBy) std::printf("   open: %s x%d\n", i.first.c_str(), i.second);
        for (const auto& i : insideBy) std::printf("   inside out: %s x%d\n", i.first.c_str(), i.second);
        for (const auto& i : againstBy) if (i.second > 30) std::printf("   against its normals: %s x%d\n", i.first.c_str(), i.second);
        check(badWeight == 0, "weights add up", badWeight);
        check(badBone == 0, "and are of bones the card has", badBone);
        check(badNormal == 0, "normals are of length one", badNormal);
        check(badColour == 0, "colours are colours", badColour);
        check(badIndex == 0, "indices are of points there are", badIndex);
        check(offBody == 0, "nothing lies far from the body", offBody);
        check(open == 0, "what is closed is closed", open);
        check(inside == 0, "and not inside out", inside);
        check((double)against / tris < 0.004, "faces look the way their normals do", (double)against / tris);
        check((double)empty / tris < 0.03, "few triangles without an area", (double)empty / tris);
    }

    // ---- nothing comes through when they move -------------------------------------------------------
    {
        struct Posed { const char* name; FolkPose p; };
        std::vector<Posed> poses;
        FolkWho who; who.seed = 11;
        for (FolkAct a : { FolkAct::Stand, FolkAct::Phone, FolkAct::Sit, FolkAct::SitCrossed, FolkAct::Pockets }) { FolkPose p; folkPose(a, 3.0f, who, folkFitFor(a), p); poses.push_back({ a == FolkAct::Stand ? "stand" : a == FolkAct::Phone ? "phone" : a == FolkAct::Sit ? "sit" : a == FolkAct::SitCrossed ? "sit crossed" : "pockets", p }); }
        for (float s : { 0.0f, 0.25f, 0.5f, 0.75f }) { FolkPose p; walking(s, who, p); poses.push_back({ "walk", p }); }
        std::vector<Mat4> bones(poses.size() * kHumanSkinBoneCount);
        for (size_t i = 0; i < poses.size(); ++i) folkBones(poses[i].p, rig, Mat4::identity(), &bones[i * kHumanSkinBoneCount]);
        for (int l = 0; l < 2; ++l) {
            std::map<std::string, std::pair<int, float>> through;
            std::vector<int> per(poses.size(), 0);
            long pairs = 0, poke = 0, bound = 0;
            float worst = 0;
            std::vector<Vec3> at[2];
            // Arms go where they like; only a sleeve is asked whether the arm stays in it.
            auto arm = [&](const SkinVertex& v) { int w = 0; for (int j = 0; j < 4; ++j) for (int s = 0; s < 2; ++s) if (v.bone[j] == rig.upperarm[s] || v.bone[j] == rig.lowerarm[s] || v.bone[j] == rig.hand[s]) w += v.weight[j]; return w > 127; };
            for (size_t mi = 0; mi < models.size(); ++mi) {
                // Police and riders wear these only for the moment until their real clothes are cut.
                if (!(town.members()[(size_t)models[mi].member].share > 0.0f)) continue;
                const TfMesh& me = models[mi].mesh[l];
                std::vector<Pair> under;
                std::vector<Tri> hi;
                for (const TfPiece& h : me.pieces) {
                    if (h.layer < 1 || h.layer > 3) continue;
                    trisOf(me, h, hi);
                    if (hi.size() < 40) continue;
                    Vec3 lo(9, 9, 9), up(-9, -9, -9);
                    for (const Tri& t : hi) for (const Vec3& p : t.p) { lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)); up = Vec3(std::max(up.x, p.x), std::max(up.y, p.y), std::max(up.z, p.z)); }
                    for (const TfPiece& w : me.pieces) {
                        // What the hands do is the poses' affair.
                        if (w.layer >= h.layer || w.name == "palm" || w.name == "finger" || w.name == "thumb") continue;
                        for (int k = 0; k < 2; ++k) {
                            std::set<uint32_t> seen;
                            for (uint32_t i = w.from[k]; i < w.to[k]; ++i) {
                                const uint32_t vi = me.part[k].idx[i];
                                if (!seen.insert(vi).second) continue;
                                const SkinVertex& v = me.part[k].v[vi];
                                if (v.pos.x < lo.x || v.pos.x > up.x || v.pos.y < lo.y + 0.03f || v.pos.y > up.y - 0.03f || v.pos.z < lo.z || v.pos.z > up.z) continue;
                                Pair best; best.gap = 0.07f; best.hp = -1;
                                for (const Tri& t : hi) { float d, a, b; if (ray(v.pos, v.nrm, t, d, a, b) && d < best.gap && dot(cross(t.p[1] - t.p[0], t.p[2] - t.p[0]), v.nrm) > 0) { best.gap = d; best.hp = t.part; best.ht = t.at; best.a = a; best.b = b; } }
                                if (best.hp >= 0 && arm(v) == arm(me.part[best.hp].v[me.part[best.hp].idx[best.ht]])) { best.part = k; best.v = vi; best.low = w.name.c_str(); best.high = h.name.c_str(); under.push_back(best); }
                            }
                        }
                    }
                }
                bound += (long)under.size();
                for (size_t pi = 0; pi < poses.size(); ++pi) {
                    skin(me, &bones[pi * kHumanSkinBoneCount], at);
                    for (const Pair& u : under) {
                        const uint32_t* id = &me.part[u.hp].idx[u.ht];
                        const Vec3 a = at[u.hp][id[0]], b = at[u.hp][id[1]], c = at[u.hp][id[2]], n = normalizeSafe(cross(b - a, c - a), Vec3(0, 1, 0));
                        const float out = dot(at[u.part][u.v] - (a + (b - a) * u.a + (c - a) * u.b), n);
                        ++pairs;
                        if (out > 0.012f) { ++poke; ++per[pi]; worst = std::max(worst, out); auto& t = through[std::string(u.low) + " through " + u.high]; ++t.first; t.second = std::max(t.second, out); }
                    }
                }
            }
            std::printf("%s: %ld points lie under something; of %ld looked at, %ld came out by more than 12 mm (worst %.0f mm)\n", l ? "middle" : "near", bound, pairs, poke, worst * 1000.0f);
            std::vector<std::pair<int, std::string>> v;
            for (const auto& t : through) { char s[160]; std::snprintf(s, sizeof(s), "%s: %d, %.0f mm", t.first.c_str(), t.second.first, t.second.second * 1000.0f); v.push_back({ t.second.first, s }); }
            std::sort(v.rbegin(), v.rend());
            for (size_t i = 0; i < v.size() && i < 14; ++i) std::printf("   %s\n", v[i].second.c_str());
            for (size_t i = 0; i < poses.size(); ++i) std::printf("%s %d  ", poses[i].name, per[i]);
            std::printf("\n");
            check(bound > (l ? 5000 : 12000), "there is something under the clothes", (double)bound);
            // Upright nothing may be seen; in the crease of the lap, where the hem lies on the thighs, a little may.
            double up = 0, down = 0;
            for (size_t i = 0; i < poses.size(); ++i) (std::strncmp(poses[i].name, "sit", 3) ? up : down) += (double)per[i];
            up /= 7.0 * (double)bound; down /= 2.0 * (double)bound;
            check(up < 0.0005, l ? "middle: standing, on the phone and walking nothing comes through" : "near: standing, on the phone and walking nothing comes through", up);
            check(down < (l ? 0.11 : 0.055), l ? "middle: sitting only a little, in the lap" : "near: sitting only a little, in the lap", down);
        }
    }

    // ---- different ------------------------------------------------------------------------------------
    {
        std::set<std::string> kinds, hair;
        int women = 0, children = 0, old = 0, heavy = 0, thin = 0, hats = 0, bags = 0, looks = 0;
        for (const auto& c : cast) { women += c.who.fig.female >= 0.5f; children += c.who.fig.child; old += c.who.fig.age >= 60; heavy += c.who.fig.fat > 0.7f; thin += c.who.fig.fat < -0.35f; }
        for (size_t i = 0; i < models.size(); ++i) { const auto& w = cast[(size_t)models[i].member].wear[models[i].dress]; char s[64]; std::snprintf(s, sizeof(s), "%d %d %d %d", (int)w.top, (int)w.over, (int)w.low, (int)w.whole); kinds.insert(s); hats += w.hat != tfolk::TfHat::None; bags += w.bag != tfolk::TfBag::None; looks += town.looksOf((int)i); }
        std::printf("%d women, %d children, %d old, %d heavy, %d thin; %d ways to be dressed, %d models with something on the head, %d with a bag, %d looks\n", women, children, old, heavy, thin, (int)kinds.size(), hats, bags, looks);
        check(women > (int)cast.size() / 3 && children >= 7 && old >= 6 && heavy >= 6 && thin >= 6, "all kinds of people", women);
        check(kinds.size() > 80, "ways to be dressed", (double)kinds.size());
        check(looks > 800, "looks with their colours", looks);
        // Of forty in one street how many are told apart: by who it is, and in what.
        double same = 0;
        int worst = 40;
        for (int street = 0; street < 60; ++street) {
            std::set<int> who, look;
            TownsfolkMoment m; m.degrees = (float)(-5 + street % 35); m.place = (TownsfolkPlace)(street % 5);
            for (int i = 0; i < 40; ++i) { const int k = town.lookFor((uint32_t)(street * 1000 + i) * 2654435761u, m); who.insert(town.models()[(size_t)town.modelOf(k)].member); look.insert(k); }
            same += (double)who.size() / 60.0; worst = std::min(worst, (int)look.size());
        }
        check(same > 14.0, "of forty in a street so many are different persons", same);
        check(worst >= 22, "and so many look different, in the worst street", worst);
    }

    // ---- dressed for the day ------------------------------------------------------------------------------
    {
        auto share = [&](TownsfolkMoment m, auto&& what) { int n = 0; for (int i = 0; i < 1500; ++i) { const int look = town.lookFor((uint32_t)i * 7919u + 13u, m); n += what(town.memberOf(look), town.models()[(size_t)town.modelOf(look)]) ? 1 : 0; } return n / 1500.0; };
        auto coat = [&](const Townsfolk::Member& c, const Townsfolk::Model& m) { const auto o = c.wear[m.dress].over; using O = tfolk::TfOver; return o == O::Overcoat || o == O::Puffer || o == O::LongPuffer || o == O::Parka || o == O::Peacoat || o == O::Trench; };
        auto bare = [&](const Townsfolk::Member& c, const Townsfolk::Model& m) { return m.dress == Townsfolk::Warm && c.wear[m.dress].over == tfolk::TfOver::None; };
        TownsfolkMoment m;
        m.degrees = -6; const double coldCoats = share(m, coat), coldBare = share(m, bare);
        m.degrees = 31; const double hotCoats = share(m, coat), hotBare = share(m, bare);
        m.degrees = 14; const double mildCoats = share(m, coat);
        check(coldCoats > 0.60, "in the frost most are in a coat", coldCoats);
        check(coldBare < 0.02, "and hardly anybody in summer things", coldBare);
        check(hotCoats < 0.01, "in the heat nobody is", hotCoats);
        check(hotBare > 0.75, "in the heat they are in summer things", hotBare);
        check(mildCoats < 0.35, "in between a few are", mildCoats);
        auto wet = [&](const Townsfolk::Member&, const Townsfolk::Model& d) { return d.dress == Townsfolk::Wet; };
        m.degrees = 13; const double dry = share(m, wet); m.rain = 0.8f; const double rain = share(m, wet);
        check(dry < 0.005 && rain > 0.06, "raincoats come with the rain", rain);
        m = TownsfolkMoment(); m.degrees = 15;
        auto suit = [&](const Townsfolk::Member& c, const Townsfolk::Model& d) { const auto& w = c.wear[d.dress]; return w.over == tfolk::TfOver::Suit || w.over == tfolk::TfOver::Blazer; };
        m.place = TownsfolkPlace::Downtown; const double down = share(m, suit); m.place = TownsfolkPlace::Lofts; const double loft = share(m, suit);
        check(down > 0.45 && loft < 0.25 && down > 2.5 * loft, "suits are downtown", down);
        auto kid = [&](const Townsfolk::Member& c, const Townsfolk::Model&) { return c.who.fig.child; };
        m.place = TownsfolkPlace::Park; const double park = share(m, kid); m.place = TownsfolkPlace::Downtown; const double bank = share(m, kid); m.place = TownsfolkPlace::Park; m.hour = 1.0f; const double night = share(m, kid);
        check(park > 0.10 && bank < 0.06, "children are at the park and not at the bank", park);
        check(night < 0.002, "and in bed at one in the morning", night);
        auto named = [&](const char* n) { return [n](const Townsfolk::Member& c, const Townsfolk::Model&) { return std::strstr(c.name, n) != nullptr; }; };
        m = TownsfolkMoment(); m.outdoors = false; m.place = TownsfolkPlace::Kitchen;
        check(share(m, named("cook")) > 0.95, "in the kitchen are cooks", share(m, named("cook")));
        m.place = TownsfolkPlace::Works; m.outdoors = true;
        const double hands = share(m, [&](const Townsfolk::Member& c, const Townsfolk::Model&) { return (c.places >> (int)TownsfolkPlace::Works & 1) != 0; });
        check(hands > 0.80, "on a site are those who work there", hands);
        m.place = TownsfolkPlace::Shops; check(share(m, named("cook")) < 0.001, "and no cook is lost in the street", share(m, named("cook")));
        m = TownsfolkMoment(); m.act = FolkAct::Strap;
        check(share(m, kid) == 0.0, "no child holds a strap it cannot reach", share(m, kid));
        // The same one comes back in the same things, and in others when it turns cold.
        int steady = 0, person = 0;
        for (int i = 0; i < 500; ++i) { TownsfolkMoment a, b; a.degrees = 16; b.degrees = 16.4f; b.hour = 12.2f; const uint32_t s = (uint32_t)i * 104729u; steady += town.lookFor(s, a) == town.lookFor(s, a) && town.lookFor(s, a) == town.lookFor(s, b); b = a; b.degrees = -8; person += &town.memberOf(town.lookFor(s, a)) == &town.memberOf(town.lookFor(s, b)); }
        check(steady > 480, "a little later they are in the same things", steady);
        check(person == 500, "and in the frost the same person", person);
        // Whoever comes fits what they are asked to do.
        int wrong = 0, men = 0;
        for (int i = 0; i < 3000; ++i) {
            TownsfolkMoment a; a.degrees = (float)(i % 45 - 10); a.act = i % 3 ? FolkAct::Strap : FolkAct::Stand; a.sex = i % 2; a.rain = i % 5 ? 0.0f : 0.7f;
            const TownsfolkGuest g = town.arrive((uint32_t)i * 7u, a, i % 4 ? FolkCarry::Case : FolkCarry::Umbrella);
            men += !g.woman;
            wrong += g.woman != (a.sex == 1) || (g.act == FolkAct::Strap && g.scale < 0.95f) || (g.child && g.carry == FolkCarry::Case) || (town.bagged(g.look) && g.carry == FolkCarry::Case);
        }
        check(wrong == 0 && men == 1500, "whoever arrives can do what they came for, and has one bag", wrong);
        float lo = 9, hi = 0; for (int i = 0; i < 3000; ++i) { const int look = town.lookFor((uint32_t)i * 31u, TownsfolkMoment()); const float s = town.stature(look, (uint32_t)i); lo = std::min(lo, s); hi = std::max(hi, s); }
        check(lo >= 0.55f && lo < 0.75f && hi > 1.03f && hi <= 1.12f, "statures go from a small child to a tall man", lo);
    }

    // ---- what it costs --------------------------------------------------------------------------------------
    {
        TownsfolkMoment m; int s = 0;
        t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 20000; ++i) { m.degrees = (float)(i % 40 - 8); s += town.lookFor((uint32_t)i, m); }
        const double each = ms(t0) / 20000.0;
        check(each < 0.05 && s != 0, "to choose one takes so many microseconds", each * 1000.0);
        t0 = std::chrono::steady_clock::now();
        Vec3 c; for (int f = 0; f < 200; ++f) for (int i = 0; i < 300; ++i) c += town.tintOf(i * 16 + i % 5) * (float)Townsfolk::levelFor((float)i, false);
        const double frame = ms(t0) / 200.0;
        check(frame < 0.05 && c.x > 0, "three hundred looked up for a frame, ms", frame);
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
