// grow.cpp - grows every hairstyle, the brows, the lashes and the beards on the heads the
// game wears, and writes assets/character/<man|woman>/hair/<style>.hair.
//   tools\hair\hair.bat grow [-who man|woman] [-only crop,bob] [-people assets\character] [-out dir] [-check from.hair]
//   -new: the anatomical heads, new_man and new_woman
// After a change of the heads run it without arguments: nothing else has to be touched.
// -check lays a style of another head on this one, the proof that layOn() works.
#include "../../forge/lib/hair/styles.h"
#include <cstring>
#include <direct.h>

int main(int argc, char** argv) {
    std::string set, who, only, people = "assets/character", out, from;
    for (int i = 1; i < argc; ++i) { auto next = [&] { return i + 1 < argc ? argv[++i] : (char*)""; }; if (!strcmp(argv[i], "-new")) set = "new_"; else if (!strcmp(argv[i], "-who")) who = next(); else if (!strcmp(argv[i], "-only")) only = std::string(",") + next() + ","; else if (!strcmp(argv[i], "-people")) people = next(); else if (!strcmp(argv[i], "-out")) out = next(); else if (!strcmp(argv[i], "-check")) from = next(); else { printf("unknown: %s\n", argv[i]); return 2; } }
    int bad = 0;
    for (int w = 0; w < 2; ++w) {
        const std::string sex = w ? "woman" : "man", name = set + sex; if (!who.empty() && who != sex) continue; hair::Head h; std::string err; if (!hair::loadHead(people + "/" + name + "/resident.mesh", h, err)) { printf("%s\n", err.c_str()); return 1; }
        const hair::Marks& m = h.m; const float E = m.eye.y; auto rel = [&](const Vec3& p) { return Vec3(p.x, p.y - E, p.z)*1000.f; }; const Vec3 ear = rel(m.ear), top = rel(m.vertex), chin = rel(m.chin), mouth = rel(m.mouth);
        printf("%s: %zu skin vertices, eye y %.4f x %.4f z %.4f; mm from the eyes: ear %.0f %.0f %.0f, top %.0f, chin %.0f (z %.0f), mouth %.0f, half width %.0f; %zu lash roots\n", name.c_str(), h.skin.p.size(), E, m.eye.x, m.eye.z, ear.x, ear.y, ear.z, top.y, chin.y, chin.z, mouth.y, m.side*1000, h.lash.size());
        pm::HairSolid head, trunk; pm::makeHairSolids(h.all, head, trunk); const std::string dir = (out.empty() ? people : out) + "/" + name + "/hair"; _mkdir((( out.empty() ? people : out) + "/" + name).c_str()); _mkdir(dir.c_str());
        if (!from.empty()) { pm::HairAsset a; if (!a.load(from, err)) { printf("%s\n", err.c_str()); return 1; } a.layOn(h.skin); a.head = head; a.trunk = trunk; const auto sag = hair::hold(a, h.skin, 26); printf("  laid over: sag %.1f mm (worst %.0f)\n", sag.first*1000, sag.second*1000); a.save(dir + "/laid.hair"); continue; }
        for (const hair::StyleName& n : hair::styleList()) {
            if (n.who != 'b' && n.who != sex[0]) continue; if (!only.empty() && only.find(std::string(",") + n.id + ",") == std::string::npos) continue;
            const double t = forge::now(); pm::HairAsset a; if (!hair::growNamed(h, n.id, head, trunk, a)) { printf("  FAIL %s grows nothing\n", n.id); ++bad; continue; }
            float lo = 9, hi = 0; int in = 0; double mean = 0; for (float q : a.seg) { lo = std::min(lo, q*15); hi = std::max(hi, q*15); mean += q*15/a.seg.size(); } if (a.kind == pm::HairKind::Scalp) for (size_t i = 0; i < a.rest.size(); ++i) if (i % 16 > 1 && a.head.at(hair::v3(a.rest[i])) < 0) ++in;
            float front = 9; for (size_t i = 15; i < a.rest.size(); i += 16) if (a.rest[i].z > m.ear.z - h.skin.head.z + .03f) front = std::min(front, a.rest[i].y + h.skin.head.y - m.chin.y);
            std::pair<float,float> sag(0, 0); if (a.kind == pm::HairKind::Scalp) { pm::HairAsset b = a; sag = hair::hold(b, h.skin, 0); }
            printf("  %-10s %5d guides %6zu hairs, %4.0f to %3.0f mm (mean %3.0f), %d points in the head, sag %.1f mm (worst %.0f), front ends %+.0f mm from the chin, %.1f s\n", n.id, a.guides(), a.strand.size(), lo*1000, hi*1000, mean*1000, in, sag.first*1000, sag.second*1000, front*1000, forge::now() - t);
            if (!a.save(dir + "/" + n.id + ".hair")) { printf("cannot write %s\n", dir.c_str()); return 1; } } }
    return bad ? 1 : 0;
}
